#include "vmlinux.h"
#include <bpf/bpf_core_read.h>
#include <bpf/bpf_endian.h>
#include <bpf/bpf_helpers.h>
#include <bpf/bpf_tracing.h>

char LICENSE[] SEC("license") = "GPL";

struct event {
  __u32 pid;
  char comm[16];

  __u32 daddr;
  __u16 dport;
};

struct {
  __uint(type, BPF_MAP_TYPE_RINGBUF);
  __uint(max_entries, 256 * 1024);
} events SEC(".maps");

SEC("kprobe/tcp_v4_connect")
int BPF_KPROBE(tcp_v4_connect, struct sock *sk, struct sockaddr *uaddr,
               int addr_len) {

  struct sockaddr_in sin = {};

  struct event *e;

  if (bpf_probe_read_kernel(&sin, sizeof(sin), uaddr) != 0)
    return 0;

  bpf_printk("family=%d port=0x%x addr=0x%x", sin.sin_family, sin.sin_port,
             sin.sin_addr.s_addr);

  bpf_printk("tcp_v4_connect pid=%d", bpf_get_current_pid_tgid() >> 32);
  /*
  //  * 到这里数据已经成功读取，
  //  * 再申请 ringbuf
  //  */
  e = bpf_ringbuf_reserve(&events, sizeof(*e), 0);
  if (!e)
    return 0;

  e->pid = bpf_get_current_pid_tgid() >> 32;

  bpf_get_current_comm(e->comm, sizeof(e->comm));
  //
  e->daddr = sin.sin_addr.s_addr;
  e->dport = bpf_ntohs(sin.sin_port);
  bpf_printk("dst=%pI4:%d", &sin.sin_addr.s_addr, bpf_ntohs(sin.sin_port));

  bpf_ringbuf_submit(e, 0);

  return 0;
}
