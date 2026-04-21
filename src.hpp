// Only standard headers allowed per spec
#include <iostream>
#include <stdexcept>

// Exception type as specified
struct divided_by_zero final : std::exception {
public:
    divided_by_zero() = default;
    ~divided_by_zero() = default;
    const char *what() const noexcept override { return "Divided by zero!"; }
};

template <typename _Tp>
struct fraction {
private:
    _Tp num; // numerator
    _Tp den; // denominator (> 0 unless zero fraction)

    static _Tp abs_val(const _Tp &x) {
        return (x < _Tp()) ? -x : x;
    }

    static _Tp gcd(_Tp a, _Tp b) {
        a = abs_val(a);
        b = abs_val(b);
        while (b != _Tp()) {
            _Tp r = a % b;
            a = b;
            b = r;
        }
        return a;
    }

    // Normalize to simplest terms; keep denominator positive; 0 as 0/1
    void normalize() {
        if (num == _Tp()) { // zero
            den = _Tp(1);
            return;
        }
        if (den < _Tp()) {
            num = -num;
            den = -den;
        }
        _Tp g = gcd(num, den);
        if (g != _Tp(0) && g != _Tp(1)) {
            num /= g;
            den /= g;
        }
    }

    // Safe cross-cancel multiplication to reduce overflow risk
    static void mul_cross_reduce(_Tp &a, _Tp &b, _Tp &c, _Tp &d) {
        // Reduce a/d and c/b before multiplication
        _Tp g1 = gcd(a, d);
        if (g1 != _Tp()) { a /= g1; d /= g1; }
        _Tp g2 = gcd(c, b);
        if (g2 != _Tp()) { c /= g2; b /= g2; }
    }

    // pow for non-negative exponent
    static _Tp fast_pow(_Tp base, long long exp) {
        _Tp res = _Tp(1);
        while (exp > 0) {
            if (exp & 1LL) res = res * base;
            base = base * base;
            exp >>= 1LL;
        }
        return res;
    }

public:
    // Constructors
    fraction() : num(_Tp()), den(_Tp(1)) {}
    fraction(_Tp x) : num(x), den(_Tp(1)) { normalize(); }
    fraction(_Tp x, _Tp y) : num(x), den(y) { normalize(); }

    // Arithmetic operators (return new fraction)
    fraction operator+(const fraction &other) const {
        // (a/b) + (c/d) = (a*(d/g1) + c*(b/g2)) / lcm where cross-cancel
        _Tp a = num, b = den, c = other.num, d = other.den;
        // Reduce before multiply to avoid overflow
        _Tp g1 = gcd(a, d);
        if (g1 != _Tp()) { a /= g1; d /= g1; }
        _Tp g2 = gcd(c, b);
        if (g2 != _Tp()) { c /= g2; b /= g2; }
        // Now denominator is b*d, numerator is a*d + c*b
        fraction res;
        res.num = a * d + c * b;
        res.den = b * d;
        if (res.den == _Tp()) throw divided_by_zero();
        res.normalize();
        return res;
    }

    fraction operator-(const fraction &other) const {
        _Tp a = num, b = den, c = other.num, d = other.den;
        _Tp g1 = gcd(a, d);
        if (g1 != _Tp()) { a /= g1; d /= g1; }
        _Tp g2 = gcd(c, b);
        if (g2 != _Tp()) { c /= g2; b /= g2; }
        fraction res;
        res.num = a * d - c * b;
        res.den = b * d;
        if (res.den == _Tp()) throw divided_by_zero();
        res.normalize();
        return res;
    }

    fraction operator*(const fraction &other) const {
        _Tp a = num, b = den, c = other.num, d = other.den;
        mul_cross_reduce(a, b, c, d);
        fraction res;
        res.num = a * c;
        res.den = b * d;
        if (res.den == _Tp()) throw divided_by_zero();
        res.normalize();
        return res;
    }

    fraction operator/(const fraction &other) const {
        if (other.num == _Tp()) throw divided_by_zero();
        _Tp a = num, b = den, c = other.num, d = other.den;
        // (a/b) / (c/d) = (a*d) / (b*c)
        // Cross reduce a with c and d with b
        _Tp g1 = gcd(a, c);
        if (g1 != _Tp()) { a /= g1; c /= g1; }
        _Tp g2 = gcd(d, b);
        if (g2 != _Tp()) { d /= g2; b /= g2; }
        fraction res;
        res.num = a * d;
        res.den = b * c;
        if (res.den == _Tp()) throw divided_by_zero();
        res.normalize();
        return res;
    }

    fraction operator^(long long e) const {
        if (e == 0) {
            // By spec, 0^0 is 1
            return fraction(_Tp(1));
        }
        if (num == _Tp()) {
            if (e < 0) throw divided_by_zero();
            return fraction(_Tp()); // 0/1
        }
        bool neg = (e < 0);
        long long exp = neg ? -e : e;
        _Tp n = fast_pow(abs_val(num), exp);
        _Tp d = fast_pow(den, exp);
        fraction res;
        // Apply sign from numerator if original num was negative and exponent odd
        if (num < _Tp() && (exp & 1LL)) n = -n;
        if (neg) std::swap(n, d);
        res.num = n;
        res.den = d;
        if (res.den == _Tp()) throw divided_by_zero();
        res.normalize();
        return res;
    }

    // Compound assignments
    fraction &operator+=(const fraction &other) { return *this = (*this + other); }
    fraction &operator-=(const fraction &other) { return *this = (*this - other); }
    fraction &operator*=(const fraction &other) { return *this = (*this * other); }
    fraction &operator/=(const fraction &other) { return *this = (*this / other); }
    fraction &operator^=(long long e) { return *this = (*this ^ e); }

    // Conversions
    explicit operator double() const {
        // static_cast to double is guaranteed
        return static_cast<double>(num) / static_cast<double>(den);
    }
    explicit operator bool() const { return num != _Tp(); }

    // Friends for comparison and output
    friend bool operator==(const fraction &lhs, const fraction &rhs) {
        // Assuming normalized forms
        return lhs.num == rhs.num && lhs.den == rhs.den;
    }
    friend bool operator<(const fraction &lhs, const fraction &rhs) {
        // Compare a/b < c/d => a*d < c*b
        return lhs.num * rhs.den < rhs.num * lhs.den;
    }
    friend std::ostream &operator<<(std::ostream &os, const fraction &f) {
        os << f.num << '/' << f.den;
        return os;
    }
};

