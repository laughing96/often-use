#include <stdio.h>
#include <stdlib.h>
#include <signal.h>

#include <bpf/libbpf.h>

#include "netmon.skel.h"

static volatile sig_atomic_t exiting = 0;

static void sig_handler(int sig){
    exiting = 1;
}

struct event {
    __u32 pid;
    char comm[16];
};

static int handle_event(void *ctx, void *data, size_t data_sz){
    const struct event *e = data;

    printf("%-8u %-16s\n", e->pid, e->comm);

    return 0;
}

int main(void){
    struct netmon_bpf *skel = NULL;
    struct ring_buffer *rb = NULL;
    int err;

    libbpf_set_strict_mode(LIBBPF_STRICT_ALL);

    signal(SIGINT, sig_handler);
    signal(SIGTERM, sig_handler);
    
// =========================================
// open BPF skeleton
// =========================================
    skel = netmon_bpf__open();
    if (!skel){
        fprintf(stderr, "failed to open BPF skeleton\n");
        return 1;
    }

// =========================================
// load BPF program into kernel
// =========================================
//
    err = netmon_bpf__load(skel);
    if (err) {
        fprintf(stderr, "failed to load BPF skeleton:%d\n", err);
        goto cleanup;
    }

// =========================================
// Attach kprobe tcp_v4_connect
// =========================================
    err = netmon_bpf__attach(skel);
    if (err){
        fprintf(stderr, "failed to attach BPF skeleton :%d \n", err);
        goto cleanup;
    }
// =========================================
// Create Ring buffer consumer
// =========================================
    rb = ring_buffer__new(
            bpf_map__fd(skel->maps.events),
            handle_event,
            NULL,
            NULL
            );

    if (!rb){
        fprintf(stderr, "failed to create ring buffer\n");
        err = 1;
        goto cleanup;
    }

    printf("%-8s %-16s\n", "PID","COMM");
    printf(" =========================================\n");
// =========================================
// Continuously consume events
// =========================================

    while(!exiting){
        err = ring_buffer__poll(rb, 100);

        if (err == -EINTR)
            break;

        if (err <0){
            fprintf(stderr, "ring buffer poll failed: %d\n", err);
            break;
        }
    }

cleanup:
    ring_buffer__free(rb);
    netmon_bpf__destroy(skel);

    return err < 0 ? -err : err;

}
