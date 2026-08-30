## pre
sudo apt install -y bpftrace clang llvm libbpf-dev linux-tools-common linux-tools-generic gcc make git
sudo apt install -y bpftool

## base
1. sudo bpftool btf dump file /sys/kernel/btf/vmlinux format c > vmlinux.h
2. llvm-objdump -d prog load verifier_log.bpf.o /sys/fs/bpf/verifier_log
3. clang -O0 -g -target bpf -D__TARGET_ARCH_arm64 -c verifier_bad.bpf.c -o verifier_bad.bpf.o
4. sudo bpftool -d prog load verifier_log.bpf.o /sys/fs/bpf/verifier_log
5. sudo bpftool prog dump xlated name test
6. llvm-objdump -h process.bpf.o



## suffix
<!-- sudo apt install clangd -->
sudo bpftool prog list
sudo bpftool prog show id 157
sudo bpftool prog dump xlated id 157


## debug
查看 bpf_printk
sudo cat /sys/kernel/debug/tracing/trace_pipe


## other
%p 指针打印
%pI4 直接打印成点分十进制

family =2 是IPV4

inet_ntop net to presentation 
bpf_ntohs 端口转化
bpf_ntohl 地址转化 bpf 不转, 用户态转

bpf_probe_read_kernel vs bpf_probe_read_user

tcp_v4_connect(sock *sk, struct sockaddr_unsigned *uaddr, int addr_len)
都是内核态的数据


## proc
/proc/processid/maps 使用到的32位虚拟地址 较小的是用户态
