#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>

static bool is_alpha_char(int ch) {
    unsigned char c = static_cast<unsigned char>(ch);
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

static char lower_char(int ch) {
    unsigned char c = static_cast<unsigned char>(ch);
    if (c >= 'A' && c <= 'Z') {
        return static_cast<char>(c - 'A' + 'a');
    }
    return static_cast<char>(c);
}

static bool is_space_char(int ch) {
    return ch == ' ' || ch == '\t' || ch == '\n' || ch == '\r' || ch == '\f' || ch == '\v';
}

static bool load_words(const char* path, int N, char*& pool, size_t& cnt, int& cap_words) {
    FILE* f = std::fopen(path, "r");
    if (!f) {
        return false;
    }
    pool = nullptr;
    cnt = 0;
    cap_words = 0;
    char cur[101];
    int len = 0;
    int ch;
    while ((ch = std::fgetc(f)) != EOF) {
        if (is_alpha_char(ch)) {
            if (len < 100) {
                cur[len++] = lower_char(ch);
            } else {
                len = 101;
            }
        } else {
            if (!is_space_char(ch)) {
                len = 0;
                continue;
            }
            if (len == N) {
                if (static_cast<int>(cnt) >= cap_words) {
                    int ncap = cap_words == 0 ? 32 : cap_words * 2;
                    char* np = static_cast<char*>(std::realloc(pool, static_cast<size_t>(ncap) * static_cast<size_t>(N)));
                    if (!np) {
                        std::fclose(f);
                        return false;
                    }
                    pool = np;
                    cap_words = ncap;
                }
                std::memcpy(pool + cnt * static_cast<size_t>(N), cur, static_cast<size_t>(N));
                cnt++;
            }
            len = 0;
        }
    }
    if (len == N) {
        if (static_cast<int>(cnt) >= cap_words) {
            int ncap = cap_words == 0 ? 32 : cap_words * 2;
            char* np = static_cast<char*>(std::realloc(pool, static_cast<size_t>(ncap) * static_cast<size_t>(N)));
            if (!np) {
                std::fclose(f);
                return false;
            }
            pool = np;
            cap_words = ncap;
        }
        std::memcpy(pool + cnt * static_cast<size_t>(N), cur, static_cast<size_t>(N));
        cnt++;
    }
    std::fclose(f);
    return true;
}

static bool letter_in_word(const char* w, int N, char c) {
    for (int i = 0; i < N; i++) {
        if (w[i] == c) {
            return true;
        }
    }
    return false;
}

static void score_guess(const char* secret, const char* guess, int N, char* out) {
    for (int i = 0; i < N; i++) {
        if (guess[i] == secret[i]) {
            out[i] = '+';
        } else if (letter_in_word(secret, N, guess[i])) {
            out[i] = '=';
        } else {
            out[i] = '-';
        }
    }
}

int main(int argc, char** argv) {
    if (argc < 3) {
        return 1;
    }
    int N = std::atoi(argv[2]);
    if (N <= 0 || N > 100) {
        return 1;
    }
    char* pool = nullptr;
    size_t cnt = 0;
    int cap = 0;
    if (!load_words(argv[1], N, pool, cnt, cap)) {
        std::free(pool);
        return 1;
    }
    if (cnt == 0) {
        std::puts("Ошибка: в словаре нет слов заданной длины.");
        std::free(pool);
        return 1;
    }
    std::srand(static_cast<unsigned>(std::time(nullptr)));
    size_t pick = static_cast<size_t>(std::rand()) % cnt;
    char* secret = pool + pick * static_cast<size_t>(N);
    char guess_buf[128];
    char out_line[128];
    for (int attempt = 0; attempt < 6; attempt++) {
        if (!std::fgets(guess_buf, sizeof(guess_buf), stdin)) {
            break;
        }
        size_t L = std::strlen(guess_buf);
        while (L > 0 && (guess_buf[L - 1] == '\n' || guess_buf[L - 1] == '\r')) {
            guess_buf[--L] = '\0';
        }
        if (L != static_cast<size_t>(N)) {
            attempt--;
            continue;
        }
        bool ok = true;
        for (size_t i = 0; i < L; i++) {
            if (!is_alpha_char(static_cast<unsigned char>(guess_buf[i]))) {
                ok = false;
                break;
            }
            guess_buf[i] = lower_char(static_cast<unsigned char>(guess_buf[i]));
        }
        if (!ok) {
            attempt--;
            continue;
        }
        score_guess(secret, guess_buf, N, out_line);
        out_line[N] = '\0';
        std::puts(out_line);
        bool win = true;
        for (int i = 0; i < N; i++) {
            if (guess_buf[i] != secret[i]) {
                win = false;
                break;
            }
        }
        if (win) {
            std::puts("win!");
            std::free(pool);
            return 0;
        }
    }
    std::printf("The word was: ");
    for (int i = 0; i < N; i++) {
        std::putchar(secret[i]);
    }
    std::putchar('\n');
    std::free(pool);
    return 0;
}
