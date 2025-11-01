#include <windows.h>
#include <stdio.h>

int main() {
    unsigned char data[] = { 0x4D, 0x5A };
    void *mem = VirtualAlloc(NULL, sizeof(data), MEM_COMMIT, PAGE_EXECUTE_READWRITE);
    memcpy(mem, data, sizeof(data));
    ((void(*)())mem)();
    return 0;
}