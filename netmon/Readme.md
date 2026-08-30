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

