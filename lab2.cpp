#include <iostream>
#include <string>
#include <vector>
#include <chrono>
#include <iomanip>
#include <algorithm>
#include <cmath>
#include <cstring>

// ==================== Настройка для работы с русским языком ====================
void setup_russian_locale() {
    setlocale(LC_ALL, "ru_RU.UTF-8");
}

// ==================== 1. Наивный алгоритм ====================
size_t str_find(const std::string& str, const std::string& substr) {
    if (substr.empty()) return 0;
    if (substr.size() > str.size()) return std::string::npos;

    for (size_t i = 0; i <= str.size() - substr.size(); ++i) {
        size_t j = 0;
        while (j < substr.size() && str[i + j] == substr[j]) {
            ++j;
        }
        if (j == substr.size()) {
            return i;
        }
    }
    return std::string::npos;
}

// ==================== 2. Алгоритм Рабина-Карпа ====================
size_t rk_find(const std::string& str, const std::string& substr) {
    if (substr.empty()) return 0;
    if (substr.size() > str.size()) return std::string::npos;

    const size_t base = 257;      // основание (обычно больше размера алфавита)
    const size_t mod = 1'000'000'007;  // большое простое число для хеширования

    // Вычисляем base^(m-1) % mod
    size_t h = 1;
    for (size_t i = 0; i < substr.size() - 1; ++i) {
        h = (h * base) % mod;
    }

    // Вычисляем хеш подстроки
    size_t substr_hash = 0;
    for (char c : substr) {
        substr_hash = (substr_hash * base + static_cast<size_t>(c)) % mod;
    }

    // Вычисляем первый хеш окна
    size_t window_hash = 0;
    for (size_t i = 0; i < substr.size(); ++i) {
        window_hash = (window_hash * base + static_cast<size_t>(str[i])) % mod;
    }

    // Проверка первого окна
    if (window_hash == substr_hash && str.compare(0, substr.size(), substr) == 0) {
        return 0;
    }

    // Скользящее окно
    for (size_t i = substr.size(); i < str.size(); ++i) {
        // Удаляем левый символ и добавляем правый
        window_hash = (window_hash + mod - (static_cast<size_t>(str[i - substr.size()]) * h) % mod) % mod;
        window_hash = (window_hash * base + static_cast<size_t>(str[i])) % mod;

        if (window_hash == substr_hash) {
            // Проверяем на случай коллизии
            if (str.compare(i - substr.size() + 1, substr.size(), substr) == 0) {
                return i - substr.size() + 1;
            }
        }
    }

    return std::string::npos;
}

// ==================== 3. Алгоритм Кнута-Морриса-Пратта ====================
std::vector<size_t> compute_prefix_function(const std::string& pattern) {
    std::vector<size_t> pi(pattern.size(), 0);

    for (size_t i = 1; i < pattern.size(); ++i) {
        size_t j = pi[i - 1];

        while (j > 0 && pattern[i] != pattern[j]) {
            j = pi[j - 1];
        }

        if (pattern[i] == pattern[j]) {
            ++j;
        }

        pi[i] = j;
    }

    return pi;
}

size_t kmp_find(const std::string& str, const std::string& substr) {
    if (substr.empty()) return 0;
    if (substr.size() > str.size()) return std::string::npos;

    std::vector<size_t> pi = compute_prefix_function(substr);

    size_t j = 0;  // количество совпавших символов

    for (size_t i = 0; i < str.size(); ++i) {
        while (j > 0 && str[i] != substr[j]) {
            j = pi[j - 1];
        }

        if (str[i] == substr[j]) {
            ++j;
        }

        if (j == substr.size()) {
            return i - substr.size() + 1;
        }
    }

    return std::string::npos;
}

// ==================== 4. Стандартный метод ====================
size_t std_find(const std::string& str, const std::string& substr) {
    return str.find(substr);
}

// ==================== Тестирование корректности ====================
void test_correctness() {
    struct TestCase {
        std::string str;
        std::string substr;
        size_t expected;
    };

    std::vector<TestCase> tests = {
        {"hello world", "world", 6},
        {"hello world", "hello", 0},
        {"hello world", "xyz", std::string::npos},
        {"aaaaa", "aa", 0},
        {"abcabcabc", "abc", 0},
        {"", "", 0},
        {"test", "", 0},
        {"", "test", std::string::npos},
        {"a", "a", 0},
        {"abracadabra", "cad", 4},
        // Тесты с русским языком
        {"Привет мир", "мир", 7},
        {"Здравствуй, студент!", "студент", 13},
        {"Алгоритмы поиска подстроки", "поиска", 10}
    };

    std::cout << "=== Проверка корректности работы ===\n";
    for (const auto& test : tests) {
        size_t naive = str_find(test.str, test.substr);
        size_t rk = rk_find(test.str, test.substr);
        size_t kmp = kmp_find(test.str, test.substr);
        size_t std_result = std_find(test.str, test.substr);

        bool ok = (naive == test.expected && rk == test.expected &&
                   kmp == test.expected && std_result == test.expected);

        std::cout << "Тест: \"" << test.str << "\" + \"" << test.substr << "\" -> "
                  << (ok ? "УСПЕШНО" : "НЕУДАЧА") << "\n";

        if (!ok) {
            std::cout << "  Ожидалось: " << test.expected
                      << ", Получено: naive=" << naive << ", rk=" << rk
                      << ", kmp=" << kmp << ", std=" << std_result << "\n";
        }
    }
    std::cout << std::endl;
}

// ==================== Производительность ====================
class Timer {
public:
    Timer() : start_(std::chrono::high_resolution_clock::now()) {}

    double elapsed() const {
        auto end = std::chrono::high_resolution_clock::now();
        return std::chrono::duration<double, std::micro>(end - start_).count();
    }

    void reset() {
        start_ = std::chrono::high_resolution_clock::now();
    }

private:
    std::chrono::time_point<std::chrono::high_resolution_clock> start_;
};

double measure_time(size_t (*func)(const std::string&, const std::string&),
                    const std::string& str, const std::string& substr, int iterations = 100) {
    Timer timer;
    for (int i = 0; i < iterations; ++i) {
        func(str, substr);
    }
    return timer.elapsed() / iterations;
}

void benchmark() {
    // Подготовка тестовых данных
    std::string small_text = "Lorem ipsum dolor sit amet, consectetur adipiscing elit. "
                             "Но также можно использовать русский текст для тестов.";
    std::string small_pattern = "consectetur";

    std::string medium_text(10000, 'a');
    for (size_t i = 0; i < medium_text.size(); i += 100) {
        medium_text[i] = 'b';
    }
    std::string medium_pattern = "aaaaabaaaaa";

    std::string large_text(1000000, 'a');
    large_text[large_text.size() - 1] = 'b';
    std::string large_pattern = "aaaaaaaab";

    std::string worst_text(10000, 'a');
    std::string worst_pattern(1000, 'a');
    worst_pattern[worst_pattern.size() - 1] = 'b';

    // Тест с русским текстом
    std::string russian_text = "В глубинах российской зимы, когда снег укрывал землю пушистым одеялом, "
                               "программисты писали элегантный код. Алгоритмы поиска подстроки "
                               "должны работать быстро и эффективно.";
    std::string russian_pattern = "программисты";

    struct BenchmarkCase {
        std::string name;
        std::string text;
        std::string pattern;
        int iterations;
    };

    std::vector<BenchmarkCase> cases = {
        {"Маленький текст (англ.)", small_text, small_pattern, 100000},
        {"Средний текст (10k симв.)", medium_text, medium_pattern, 1000},
        {"Большой текст (1M симв.)", large_text, large_pattern, 10},
        {"Худший случай (много повторов)", worst_text, worst_pattern, 100},
        {"Русский текст", russian_text, russian_pattern, 10000}
    };

    std::cout << "\n=== Сравнение производительности (среднее время в микросекундах) ===\n";
    std::cout << std::fixed << std::setprecision(3);

    for (const auto& test : cases) {
        std::cout << "\n--- " << test.name << " ---\n";
        std::cout << "Размер текста: " << test.text.size()
                  << ", Размер образца: " << test.pattern.size() << "\n";

        double naive_time = measure_time(str_find, test.text, test.pattern, test.iterations);
        double rk_time = measure_time(rk_find, test.text, test.pattern, test.iterations);
        double kmp_time = measure_time(kmp_find, test.text, test.pattern, test.iterations);
        double std_time = measure_time(std_find, test.text, test.pattern, test.iterations);

        std::cout << "Наивный (str_find):     " << std::setw(10) << naive_time << " мкс\n";
        std::cout << "Рабин-Карп (rk_find):   " << std::setw(10) << rk_time << " мкс\n";
        std::cout << "КМП (kmp_find):         " << std::setw(10) << kmp_time << " мкс\n";
        std::cout << "std::string::find:      " << std::setw(10) << std_time << " мкс\n";

        // Определяем самого быстрого
        double min_time = std::min({naive_time, rk_time, kmp_time, std_time});
        std::cout << "Самый быстрый: ";
        if (min_time == naive_time) std::cout << "Наивный";
        else if (min_time == rk_time) std::cout << "Рабин-Карп";
        else if (min_time == kmp_time) std::cout << "КМП";
        else std::cout << "std::string::find";
        std::cout << "\n";
    }
}

// ==================== Оптимизированная версия для задания 5* ====================
size_t rk_find_optimized(const std::string& str, const std::string& substr) {
    if (substr.empty()) return 0;
    if (substr.size() > str.size()) return std::string::npos;

    const size_t base = 257;
    const size_t mod = 1'000'000'007;

    // Предварительное выделение памяти под хеши
    std::vector<size_t> powers(substr.size());
    powers[0] = 1;
    for (size_t i = 1; i < substr.size(); ++i) {
        powers[i] = (powers[i-1] * base) % mod;
    }

    // Использование const char* для быстрого доступа
    const char* text = str.data();
    const char* pattern = substr.data();

    // Вычисление хешей с предвычисленными степенями
    size_t substr_hash = 0;
    size_t window_hash = 0;

    for (size_t i = 0; i < substr.size(); ++i) {
        substr_hash = (substr_hash * base + static_cast<size_t>(pattern[i])) % mod;
        window_hash = (window_hash * base + static_cast<size_t>(text[i])) % mod;
    }

    // Оптимизированная проверка с memcmp для быстрого сравнения
    if (window_hash == substr_hash &&
        memcmp(text, pattern, substr.size()) == 0) {
        return 0;
    }

    const size_t last_pos = str.size() - substr.size();
    const size_t m = substr.size();

    for (size_t i = 1; i <= last_pos; ++i) {
        window_hash = (window_hash + mod -
                      (static_cast<size_t>(text[i-1]) * powers[m-1]) % mod) % mod;
        window_hash = (window_hash * base + static_cast<size_t>(text[i+m-1])) % mod;

        if (window_hash == substr_hash &&
            memcmp(text + i, pattern, m) == 0) {
            return i;
        }
    }

    return std::string::npos;
}

void benchmark_optimized() {
    std::cout << "\n=== Сравнение исходной и оптимизированной версий (Рабина-Карпа) ===\n";

    std::string test_text(50000, 'a');
    test_text[25000] = 'b';
    std::string test_pattern = "aaaaabaaaaa";

    int iterations = 1000;

    double original_time = measure_time(rk_find, test_text, test_pattern, iterations);
    double optimized_time = measure_time(rk_find_optimized, test_text, test_pattern, iterations);

    std::cout << std::fixed << std::setprecision(3);
    std::cout << "Исходная версия:    " << std::setw(10) << original_time << " мкс\n";
    std::cout << "Оптимизированная:   " << std::setw(10) << optimized_time << " мкс\n";
    std::cout << "Ускорение:          " << std::setw(10) << (original_time / optimized_time) << "x\n";
}

// ==================== main ====================
int main() {
    // Настройка русской локали для корректного вывода
    setup_russian_locale();

    std::cout << "╔══════════════════════════════════════════════════════════════╗\n";
    std::cout << "║     Лабораторная работа: Алгоритмы поиска подстроки         ║\n";
    std::cout << "╚══════════════════════════════════════════════════════════════╝\n\n";

    test_correctness();
    benchmark();

    // Дополнительный тест для оптимизированной версии (задание со звездочкой)
    std::cout << "\n╔══════════════════════════════════════════════════════════════╗\n";
    std::cout << "║                Задание 5* (со звездочкой)                    ║\n";
    std::cout << "╚══════════════════════════════════════════════════════════════╝\n";
    benchmark_optimized();

    std::cout << "\nНажмите Enter для выхода...";
    std::cin.get();

    return 0;
}
