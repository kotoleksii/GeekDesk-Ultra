#include <cstdio>
#include <geekdesk/SensitiveBytes.h>

int main() {
    char bytes[] = "request password token csrf";
    {
        geekdesk::SensitiveBytes wipe(bytes, sizeof(bytes));
    }
    for (size_t i = 0; i < sizeof(bytes); ++i) {
        if (bytes[i] != 0) return 1;
    }
    std::puts("1 sensitive buffer wipe check passed");
    return 0;
}
