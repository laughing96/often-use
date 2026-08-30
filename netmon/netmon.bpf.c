#include "vmlinux.h"

#include <bpf/bpf_helpers.h>
#include <bpf/bpf_tracing.h>

char LICENSE[] SEC("license") = "GPL";

struct event {
    __u32 pid;
    char comm[16];
};

struct {
    __uint(type, BPF_MAP_TYPE_RINGBUF);
    __uint(max_entries, 1 << 24);
} events SEC(".maps");

SEC("kprobe/tcp_v4_connect")
int BPF_KPROBE(tcp_connect)
{
    struct event *e;

    e = bpf_ringbuf_reserve(
            &events,
            sizeof(*e),
            0
            );
    if (!e)
        return 0;

    e->pid = bpf_get_current_pid_tgid() >> 32;

    bpf_get_current_comm(
            &e->comm,
            sizeof(e->comm)
            );

    bpf_ringbuf_submit(e, 0);

    return 0;
}
