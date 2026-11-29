#pragma once

namespace std {
    template<typename T>
    T min(T a, T b) {
        return a < b ? a : b;
    }

    template<typename T>
    T max(T a, T b) {
        return a > b ? a : b;
    }

    template<typename T>
    T abs(T a) {
        return a >= 0 ? a : -a;
    }

    template<typename T>
    T clamp(T a, T minimum, T maximum) {
        if (a < minimum) return minimum;
        if (a > maximum) return maximum;
        return a;
    }

    template<typename T, typename U>
    T lerp(T a, T b, U t) {
        return a + (b - a) * t;
    }

    template<typename T>
    constexpr T pow(T base, int exp) {
        T result = 1;
        bool negative = exp < 0;
        unsigned int e = negative ? -static_cast<unsigned int>(exp) :  static_cast<unsigned int>(exp);

        while (e) {
            if (e & 1) result *= base;
            base *= base;
            e >>= 1;
        }

        return negative ? 1 / result : result;
    }

    // TODO learn this bc ai made
    template<typename T>
    T exp(T x) {
        T ln2 = T(0.693147180559945);
        T k = (x >= T(0)) ? T((int)(x / ln2 + T(0.5))) : T(-(int)(-x / ln2 + T(0.5)));
        T r = x - k * ln2;

        T term = T(1), sum = T(1);
        for (int i = 1; i < 20; i++) {
            term *= r / T(i);
            sum += term;
            if (term < T(1e-15)) break;
        }

        T result = sum;
        int ki = (int)k;
        if (ki > 0) { for (int i = 0; i < ki; i++) result *= T(2); }
        else        { for (int i = 0; i < -ki; i++) result /= T(2); }
        return result;
    }

    inline int floor(float a) {
        int i = static_cast<int>(a);
        if (a < 0 && a != static_cast<float>(i))
            return i - 1;
        return i;
    }

    inline float fract(const float a) {
        return a - floor(a);
    }

    inline int ceiling(float a) {
        int i = static_cast<int>(a);
        if (a > i)
            return i + 1;
        return i;
    }

    inline float sqrt(const float x) {
        if (x < 0) return 0.0f;
        if (x == 0) return 0.0f;

        float guess = x;
        float prev_guess;

        for (int i = 0; i < 4; ++i) {
            prev_guess = guess;
            guess = 0.5f * (guess + x / guess);
        }
        return guess;
    }
}
