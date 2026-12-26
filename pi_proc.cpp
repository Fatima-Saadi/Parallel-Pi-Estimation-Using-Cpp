#include <iostream>
#include <cstdio>
#include <cstdlib>
#include <chrono>
#include <fcntl.h>
#include <unistd.h>
#include <sys/wait.h>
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
    if (argc != 3) { cerr << "Usage: ./pi_proc workers n\n"; return 1; }
    int w = atoi(argv[1]);
    long long n = atoll(argv[2]);
    if (w <= 0 || n <= 0) { cerr << "workers and n must be positive\n"; return 1; }
    auto begin = chrono::steady_clock::now();

    int fd[2];
    if (pipe(fd) == -1) { perror("pipe"); return 1; }
    long long chunk = n / w;

    for (int i = 0; i < w; i++) {
        pid_t pid = fork();
        if (pid < 0) { perror("fork"); return 1; }
        if (pid == 0) {                      // child
            close(fd[0]);                    // child does not read
            long long start = i * chunk;
            long long end = (i == w - 1) ? n : start + chunk;
            double s = partialSum(start, end);
            if (write(fd[1], &s, sizeof(s)) != sizeof(s)) { perror("write"); _exit(1); }
            close(fd[1]);
            _exit(0);
        }
    }

    close(fd[1]);                            // parent does not write
    double total = 0.0, s;
    for (int i = 0; i < w; i++) {
        if (read(fd[0], &s, sizeof(s)) != sizeof(s)) {
            cerr << "failed to read a partial sum\n";
            return 1;
        }
        total += s;
    }
    close(fd[0]);
    for (int i = 0; i < w; i++) wait(NULL);  // reap every child
    double pi = 4.0 * total;
    double t = chrono::duration<double>(chrono::steady_clock::now() - begin).count();
    printf("pi = %.10f\ntime = %.4f s\n", pi, t);
    saveResult("processes", w, n, pi, t);
    return 0;
}
