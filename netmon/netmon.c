#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>

#include <arpa/inet.h>
#include <bpf/libbpf.h>
#include <unistd.h>

#include "netmon.skel.h"

static volatile sig_atomic_t exiting = 0;

static void sig_handler(int sig) { exiting = 1; }

/*
 * 必须和 netmon.bpf.c 中的 struct event 保持一致
 */
struct event {
  __u32 pid;
  char comm[16];

  __u32 daddr;
  __u16 dport;
};

static int handle_event(void *ctx, void *data, size_t data_sz) {

  const struct event *e = data;

  char ip[INET_ADDRSTRLEN];

  struct in_addr addr = {
      .s_addr = e->daddr,
  };

  if (inet_ntop(AF_INET, &addr, ip, sizeof(ip)) == NULL) {
    snprintf(ip, sizeof(ip), "unknown");
  }

  printf("PID=%u COMM=%s Destip=%s Port=%u\n", e->pid, e->comm, ip, e->dport);

  return 0;
}

int main(void) {
  struct netmon_bpf *skel = NULL;
  struct ring_buffer *rb = NULL;

  int err = 0;

  /*
   * Ctrl-C / SIGTERM
   */
  signal(SIGINT, sig_handler);
  signal(SIGTERM, sig_handler);

  /*
   * 1. Open BPF skeleton
   */
  skel = netmon_bpf__open();

  if (!skel) {
    fprintf(stderr, "failed to open BPF skeleton\n");

    return 1;
  }

  /*
   * 2. Load BPF program into kernel
   */
  err = netmon_bpf__load(skel);

  if (err) {
    fprintf(stderr, "failed to load BPF skeleton: %d\n", err);

    goto cleanup;
  }

  /*
   * 3. Attach kprobe
   *
   * SEC("kprobe/tcp_v4_connect")
   *
   * 对应：
   *
   *     tcp_v4_connect()
   */
  err = netmon_bpf__attach(skel);

  if (err) {
    fprintf(stderr, "failed to attach BPF programs: %d\n", err);

    goto cleanup;
  }

  /*
   * 4. Create ring buffer
   *
   * BPF:
   *
   *     events SEC(".maps")
   *
   * 对应：
   *
   *     skel->maps.events
   */
  rb = ring_buffer__new(bpf_map__fd(skel->maps.events), handle_event, NULL,
                        NULL);

  if (!rb) {
    fprintf(stderr, "failed to create ring buffer\n");

    err = 1;

    goto cleanup;
  }

  printf("netmon started\n");
  printf("watching tcp_v4_connect...\n");
  printf("Press Ctrl-C to exit.\n");
  printf("\n");

  /*
   * 5. Event loop
   *
   * ring_buffer__poll()
   * 会等待 BPF 程序提交 event。
   */
  while (!exiting) {

    err = ring_buffer__poll(rb, 100);

    /*
     * Ctrl-C
     */
    if (err == -EINTR) {
      err = 0;
      break;
    }

    /*
     * Other error
     */
    if (err < 0) {
      fprintf(stderr, "ring buffer poll failed: %d\n", err);

      break;
    }
  }

cleanup:

  /*
   * Free ring buffer
   */
  ring_buffer__free(rb);

  /*
   * Destroy skeleton
   *
   * 会释放 BPF object / maps / programs
   */
  netmon_bpf__destroy(skel);

  if (err < 0)
    return -err;

  return err;
}
