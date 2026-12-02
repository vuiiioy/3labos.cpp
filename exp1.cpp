#include <sys/mman.h>
#include <unistd.h>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <sstream>
#include <string>

static long read_kb(const char* key) {
    std::ifstream f("/proc/self/status");
    std::string line;
    size_t n = strlen(key);

    while (std::getline(f, line)) {
        if (line.compare(0, n, key) == 0) {
            return atol(line.c_str() + n);
        }
    }

    return -1;
}

static long minor_faults() {
    std::ifstream f("/proc/self/stat");
    std::string s(
        (std::istreambuf_iterator<char>(f)),
        std::istreambuf_iterator<char>()
    );

    size_t p = s.rfind(')');
    std::istringstream is(s.substr(p + 1));
    std::string tok;

    for (int i = 0; i <= 7; i++) {
        is >> tok;
    }

    return atol(tok.c_str());
}

static long prev_faults = 0;

static void print_mem(const char* stage, double ms = -1) {
    long vm = read_kb("VmSize:");
    long rss = read_kb("VmRSS:");
    long mf = minor_faults();

    printf(
        "%-24s VmSize=%8.2f МиБ  RSS=%8.2f МиБ  +minor faults=%9ld",
        stage,
        vm / 1024.0,
        rss / 1024.0,
        mf - prev_faults
    );

    if (ms >= 0) {
        printf("  время=%9.3f мс", ms);
    }

    printf("\n");
    prev_faults = minor_faults();
}

using clk = std::chrono::steady_clock;

static double ms_since(clk::time_point t0) {
    return std::chrono::duration<double, std::milli>(
        clk::now() - t0
    ).count();
}

int main(int argc, char** argv) {
    size_t mib = (argc > 1) ? strtoul(argv[1], nullptr, 10) : 256;
    size_t size = mib * 1024 * 1024;
    size_t page = sysconf(_SC_PAGESIZE);

    printf(
        "Размер страницы: %zu байт, блок: %zu МиБ, страниц в блоке: %zu\n",
        page, mib, size / page
    );

    print_mem("Начало");

    void* mem = mmap(
        NULL,
        size,
        PROT_READ | PROT_WRITE,
        MAP_PRIVATE | MAP_ANONYMOUS,
        -1,
        0
    );

    if (mem == MAP_FAILED) {
        perror("mmap");
        return 1;
    }

    print_mem("После выделения");

    volatile unsigned char* blk =
        static_cast<volatile unsigned char*>(mem);

    unsigned long long sum = 0;

    auto t0 = clk::now();

    for (size_t i = 0; i < size; i += page) {
        sum += blk[i];
    }

    double t_read = ms_since(t0);

    printf("Контрольная сумма чтения: %llu\n", sum);
    print_mem("После первого чтения", t_read);

    t0 = clk::now();

    for (size_t i = 0; i < size; i += page) {
        blk[i] = 1;
    }

    double t_w1 = ms_since(t0);
    print_mem("После первой записи", t_w1);

    t0 = clk::now();

    for (size_t i = 0; i < size; i += page) {
        blk[i] = 2;
    }

    double t_w2 = ms_since(t0);
    print_mem("После повторной записи", t_w2);

    size_t last = ((size - 1) / page) * page;
    size_t pos[4] = {0, page, 2 * page, last};

    for (int k = 0; k < 4; k++) {
        printf(
            "blk[%zu] = %d %s\n",
            pos[k],
            (int)blk[pos[k]],
            blk[pos[k]] == 2 ? "(OK)" : "(ОШИБКА!)"
        );
    }

    if (munmap(mem, size) != 0) {
        perror("munmap");
        return 1;
    }

    print_mem("После освобождения");

    return 0;
}
