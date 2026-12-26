#include <iostream>
#include <cstdio>
#include <cstdlib>
#include <chrono>
#include <fcntl.h>
#include <unistd.h>

using namespace std;

// sum of terms k = start .. end-1
double partialSum(long long start, long long end) {
    double sum = 0.0;
    for (long long k = start; k < end; k++) {
        double term = 1.0 / (2.0 * k + 1.0);
        if (k % 2 == 0) sum += term;
        else            sum -= term;
    }
    return sum;
}

// append one line to results.txt
void saveResult(const char* mode, int workers, long long n, double pi, double t) {
    int fd = open("results.txt", O_WRONLY | O_APPEND | O_CREAT, 0644);
    if (fd < 0) { perror("open"); exit(1); }
    char line[200];
    int len = snprintf(line, sizeof(line), "%s,%d,%lld,%.10f,%.4f\n",
                       mode, workers, n, pi, t);
    if (write(fd, line, len) != len) perror("write");
    close(fd);
}

int main(int argc, char* argv[]) {
    if (argc != 2) { cerr << "Usage: ./pi_seq n\n"; return 1; }
    long long n = atoll(argv[1]);
    if (n <= 0) { cerr << "n must be positive\n"; return 1; }
    auto begin = chrono::steady_clock::now();
    double total = partialSum(0, n);
    double pi = 4.0 * total;
    double t = chrono::duration<double>(chrono::steady_clock::now() - begin).count();
    printf("pi = %.10f\ntime = %.4f s\n", pi, t);
    saveResult("sequential", 1, n, pi, t);
    return 0;
}
