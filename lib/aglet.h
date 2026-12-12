#pragma once
#include <__msvc_int128.hpp>
#include <initializer_list>
#include <stdlib.h>
#include <string>
#include <functional>
#include <iostream>
#include <format>
#include <string_view>
#include <iterator>
#include <cstring>
#include <cmath>
#include <compare>
#include <limits>
#include <type_traits>
#include <utility>
#include <charconv>
#include <cstdlib>

#define AGLET_STRINGIFY(v) #v
#define AGLET_TOSTRING(v) AGLET_STRINGIFY(v)
#define panic(...) ::aglet_impl::__panic_at(__FILE__, __LINE__, __VA_ARGS__)
#define print(...) ::aglet_impl::__print(__VA_ARGS__)
#define println(...) ::aglet_impl::__println(__VA_ARGS__)

namespace aglet_impl
{
	void __raw_print(std::string_view s);
	void __panic(std::string_view msg);

	template<typename... Ts>
	void __print(std::format_string<Ts...> fmt, Ts&&... args)
	{
		__raw_print(std::format(fmt, std::forward<Ts>(args)...));
	}

	template<typename... Ts>
	void __println(std::format_string<Ts...> fmt, Ts&&... args)
	{
		std::string out = std::format(fmt, std::forward<Ts>(args)...);
		out.push_back('\n');
		__raw_print(out);
	}

	template<typename... Ts>
	void __panic_at(const char* file, int line, std::format_string<Ts...> fmt, Ts&&... args)
	{
		__panic(std::format("panic called at line {}, {}: {}", line, file, std::format(fmt, std::forward<Ts>(args)...)));
	}
}

namespace aglet_impl
{
	template <typename T>
	class uiwv;

	template <typename T>
	class fwv;

	template <typename T>
	struct is_uiwv : std::false_type {};

	template <typename U>
	struct is_uiwv<uiwv<U>> : std::true_type {};

	template <typename T>
	inline constexpr bool is_uiwv_v = is_uiwv<std::remove_cvref_t<T>>::value;

	template <typename T>
	struct is_fwv : std::false_type {};

	template <typename U>
	struct is_fwv<fwv<U>> : std::true_type {};

	template <typename T>
	inline constexpr bool is_fwv_v = is_fwv<std::remove_cvref_t<T>>::value;

	template <typename T>
	inline constexpr bool is_uifwv_v = is_uiwv_v<T> or is_fwv_v<T>;

	template <typename T>
	concept __int_like = (std::is_integral_v<T> and not std::is_same_v<T, bool>)
		or std::is_same_v<T, std::_Unsigned128> or std::is_same_v<T, std::_Signed128>;

	template <typename T>
	concept __builtin_num = std::is_arithmetic_v<T> and not std::is_same_v<T, bool>;

	template <typename T>
	inline constexpr bool __is_signed_v = std::numeric_limits<T>::is_signed;

	template <typename A, typename B>
	using __wider_int_t = std::conditional_t<(sizeof(A) > sizeof(B)), A,
		std::conditional_t<(sizeof(B) > sizeof(A)), B,
		std::conditional_t<__is_signed_v<A>, B, A>>>;

	template <typename A, typename B>
	using __wider_float_t = std::conditional_t<(sizeof(A) >= sizeof(B)), A, B>;

	template <typename From, typename To>
	inline constexpr bool __lossless_int_v =
		(__is_signed_v<From> == __is_signed_v<To> and sizeof(From) <= sizeof(To))
		or (not __is_signed_v<From> and __is_signed_v<To> and sizeof(From) < sizeof(To));

	template <typename T>
	struct __wrap_type
	{
		using type = std::conditional_t<(sizeof(T) < sizeof(unsigned)), unsigned, std::make_unsigned_t<T>>;
	};

	template <>
	struct __wrap_type<std::_Unsigned128> { using type = std::_Unsigned128; };

	template <>
	struct __wrap_type<std::_Signed128> { using type = std::_Unsigned128; };

	template <typename T>
	constexpr auto __raw(const T& v)
	{
		if constexpr (is_uifwv_v<T>)
		{
			return v.value();
		}
		else
		{
			return v;
		}
	}

	template <typename A, typename B>
	constexpr std::strong_ordering __int_cmp(A a, B b)
	{
		if constexpr (__is_signed_v<A> and not __is_signed_v<B>)
		{
			if (a < A(0)) return std::strong_ordering::less;
		}
		if constexpr (not __is_signed_v<A> and __is_signed_v<B>)
		{
			if (b < B(0)) return std::strong_ordering::greater;
		}
		using R = __wider_int_t<A, B>;
		const R x = static_cast<R>(a);
		const R y = static_cast<R>(b);
		return x <=> y;
	}

	enum class __op { add, sub, mul, div, rem, band, bor, bxor };

	template <__op O, typename T>
	constexpr T __int_apply(T a, T b)
	{
		if constexpr (O == __op::div or O == __op::rem)
		{
			if (b == T(0))
			{
				__panic(O == __op::div
					? "panic called: attempt to divide by zero"
					: "panic called: attempt to calculate the remainder with a divisor of zero");
			}
			if constexpr (__is_signed_v<T>)
			{
				if (a == (std::numeric_limits<T>::min)() and b == T(-1))
				{
					__panic(O == __op::div
						? "panic called: attempt to divide with overflow"
						: "panic called: attempt to calculate the remainder with overflow");
				}
			}
			if constexpr (O == __op::div)
			{
				return static_cast<T>(a / b);
			}
			else
			{
				return static_cast<T>(a % b);
			}
		}
		else
		{
			using W = typename __wrap_type<T>::type;
			const W x = static_cast<W>(a);
			const W y = static_cast<W>(b);
			if constexpr (O == __op::add) return static_cast<T>(x + y);
			else if constexpr (O == __op::sub) return static_cast<T>(x - y);
			else if constexpr (O == __op::mul) return static_cast<T>(x * y);
			else if constexpr (O == __op::band) return static_cast<T>(x & y);
			else if constexpr (O == __op::bor) return static_cast<T>(x | y);
			else return static_cast<T>(x ^ y);
		}
	}

	template <bool Left, typename T, typename S>
	constexpr T __int_shift(T a, S amount)
	{
		constexpr int bits = static_cast<int>(sizeof(T) * 8);
		if (__int_cmp(amount, 0) < 0 or __int_cmp(amount, bits) >= 0)
		{
			__panic(Left
				? "panic called: attempt to shift left with overflow"
				: "panic called: attempt to shift right with overflow");
		}
		const int n = static_cast<int>(amount);
		if constexpr (Left)
		{
			using W = typename __wrap_type<T>::type;
			return static_cast<T>(static_cast<W>(static_cast<W>(a) << n));
		}
		else
		{
			return static_cast<T>(a >> n);
		}
	}

	template <__op O, typename T>
	constexpr T __float_apply(T a, T b)
	{
		if constexpr (O == __op::add) return a + b;
		else if constexpr (O == __op::sub) return a - b;
		else if constexpr (O == __op::mul) return a * b;
		else if constexpr (O == __op::div) return a / b;
		else
		{
			static_assert(O == __op::rem, "no such float operation");
			return std::fmod(a, b);
		}
	}

	template <typename T, typename F>
	constexpr T __float_to_int(F f)
	{
		if (f != f) return T(0);
		if (f <= static_cast<F>((std::numeric_limits<T>::min)())) return (std::numeric_limits<T>::min)();
		if (f >= static_cast<F>((std::numeric_limits<T>::max)())) return (std::numeric_limits<T>::max)();
		return static_cast<T>(f);
	}

	// ui-whatever
	template <typename T>
	class uiwv
	{
		static_assert(__int_like<T>, "uiwv wraps a built-in integer type");

		T _Value{};

	public:
		using value_type = T;

		constexpr uiwv() = default;

		template <__int_like U>
		constexpr uiwv(U v) : _Value(static_cast<T>(v)) {}

		template <typename U>
		constexpr explicit(not __lossless_int_v<U, T>) uiwv(uiwv<U> v) : _Value(static_cast<T>(v.value())) {}

		template <typename U>
			requires std::is_integral_v<T>
		constexpr explicit uiwv(fwv<U> v) : _Value(__float_to_int<T>(v.value())) {}

		constexpr T value() const { return _Value; }

		constexpr operator T() const { return _Value; }

		constexpr uiwv operator+() const { return *this; }
		constexpr uiwv operator-() const requires __is_signed_v<T> { return __int_apply<__op::sub>(T(0), _Value); }
		constexpr uiwv operator~() const { return static_cast<T>(~_Value); }

		constexpr uiwv& operator++() { _Value = __int_apply<__op::add>(_Value, T(1)); return *this; }
		constexpr uiwv& operator--() { _Value = __int_apply<__op::sub>(_Value, T(1)); return *this; }
		constexpr uiwv operator++(int) { uiwv old = *this; ++*this; return old; }
		constexpr uiwv operator--(int) { uiwv old = *this; --*this; return old; }

#define AGLET_UIWV_COMPOUND(op, tag) \
		template <typename U> \
			requires __int_like<U> or is_uiwv_v<U> \
		constexpr uiwv& operator op(const U& r) \
		{ \
			_Value = __int_apply<__op::tag>(_Value, static_cast<T>(__raw(r))); \
			return *this; \
		}

		AGLET_UIWV_COMPOUND(+=, add)
		AGLET_UIWV_COMPOUND(-=, sub)
		AGLET_UIWV_COMPOUND(*=, mul)
		AGLET_UIWV_COMPOUND(/=, div)
		AGLET_UIWV_COMPOUND(%=, rem)
		AGLET_UIWV_COMPOUND(&=, band)
		AGLET_UIWV_COMPOUND(|=, bor)
		AGLET_UIWV_COMPOUND(^=, bxor)
#undef AGLET_UIWV_COMPOUND

		template <typename U>
			requires __int_like<U> or is_uiwv_v<U>
		constexpr uiwv& operator<<=(const U& r)
		{
			_Value = __int_shift<true>(_Value, __raw(r));
			return *this;
		}

		template <typename U>
			requires __int_like<U> or is_uiwv_v<U>
		constexpr uiwv& operator>>=(const U& r)
		{
			_Value = __int_shift<false>(_Value, __raw(r));
			return *this;
		}
	};

	// f-whatever
	template <typename T>
	class fwv
	{
		static_assert(std::is_floating_point_v<T>, "fwv wraps a built-in floating-point type");

		T _Value{};

	public:
		using value_type = T;

		constexpr fwv() = default;

		template <__builtin_num U>
		constexpr fwv(U v) : _Value(static_cast<T>(v)) {}

		template <typename U>
		constexpr explicit(sizeof(U) > sizeof(T)) fwv(fwv<U> v) : _Value(static_cast<T>(v.value())) {}

		template <typename U>
		constexpr explicit fwv(uiwv<U> v) : _Value(static_cast<T>(v.value())) {}

		constexpr T value() const { return _Value; }

		constexpr operator T() const { return _Value; }

		constexpr fwv operator+() const { return *this; }
		constexpr fwv operator-() const { return -_Value; }

		constexpr fwv& operator++() { _Value += T(1); return *this; }
		constexpr fwv& operator--() { _Value -= T(1); return *this; }
		constexpr fwv operator++(int) { fwv old = *this; ++*this; return old; }
		constexpr fwv operator--(int) { fwv old = *this; --*this; return old; }

#define AGLET_FWV_COMPOUND(op, tag) \
		template <typename U> \
			requires __builtin_num<U> or is_uifwv_v<U> \
		constexpr fwv& operator op(const U& r) \
		{ \
			_Value = __float_apply<__op::tag>(_Value, static_cast<T>(__raw(r))); \
			return *this; \
		}

		AGLET_FWV_COMPOUND(+=, add)
		AGLET_FWV_COMPOUND(-=, sub)
		AGLET_FWV_COMPOUND(*=, mul)
		AGLET_FWV_COMPOUND(/=, div)
		AGLET_FWV_COMPOUND(%=, rem)
#undef AGLET_FWV_COMPOUND

		fwv<T> fract()
		{
			return _Value - std::trunc(_Value);
		}

		fwv<T> abs()
		{
			return fabs(_Value);
		}

		constexpr bool is_finite() const
		{
			return _Value == _Value and _Value - _Value == T(0);
		}
	};

#define AGLET_UIWV_BINOP(op, tag) \
	template <typename A, typename B> \
	constexpr uiwv<__wider_int_t<A, B>> operator op(uiwv<A> l, uiwv<B> r) \
	{ \
		using R = __wider_int_t<A, B>; \
		return __int_apply<__op::tag>(static_cast<R>(l.value()), static_cast<R>(r.value())); \
	} \
	template <typename A, __int_like B> \
	constexpr uiwv<A> operator op(uiwv<A> l, B r) \
	{ \
		return __int_apply<__op::tag>(l.value(), static_cast<A>(r)); \
	} \
	template <__int_like A, typename B> \
	constexpr uiwv<B> operator op(A l, uiwv<B> r) \
	{ \
		return __int_apply<__op::tag>(static_cast<B>(l), r.value()); \
	}

	AGLET_UIWV_BINOP(+, add)
	AGLET_UIWV_BINOP(-, sub)
	AGLET_UIWV_BINOP(*, mul)
	AGLET_UIWV_BINOP(/, div)
	AGLET_UIWV_BINOP(%, rem)
	AGLET_UIWV_BINOP(&, band)
	AGLET_UIWV_BINOP(|, bor)
	AGLET_UIWV_BINOP(^, bxor)
#undef AGLET_UIWV_BINOP

#define AGLET_UIWV_SHIFT(op, left) \
	template <typename A, typename B> \
	constexpr uiwv<A> operator op(uiwv<A> l, uiwv<B> r) \
	{ \
		return __int_shift<left>(l.value(), r.value()); \
	} \
	template <typename A, __int_like B> \
	constexpr uiwv<A> operator op(uiwv<A> l, B r) \
	{ \
		return __int_shift<left>(l.value(), r); \
	} \
	template <__int_like A, typename B> \
	constexpr uiwv<A> operator op(A l, uiwv<B> r) \
	{ \
		return __int_shift<left>(l, r.value()); \
	}

	AGLET_UIWV_SHIFT(<<, true)
	AGLET_UIWV_SHIFT(>>, false)
#undef AGLET_UIWV_SHIFT

	template <typename A, typename B>
	constexpr bool operator==(uiwv<A> l, uiwv<B> r) { return __int_cmp(l.value(), r.value()) == 0; }

	template <typename A, typename B>
	constexpr std::strong_ordering operator<=>(uiwv<A> l, uiwv<B> r) { return __int_cmp(l.value(), r.value()); }

	template <typename A, __int_like B>
	constexpr bool operator==(uiwv<A> l, B r) { return __int_cmp(l.value(), r) == 0; }

	template <typename A, __int_like B>
	constexpr std::strong_ordering operator<=>(uiwv<A> l, B r) { return __int_cmp(l.value(), r); }

#define AGLET_FWV_BINOP(op, tag) \
	template <typename A, typename B> \
	constexpr fwv<__wider_float_t<A, B>> operator op(fwv<A> l, fwv<B> r) \
	{ \
		using R = __wider_float_t<A, B>; \
		return __float_apply<__op::tag>(static_cast<R>(l.value()), static_cast<R>(r.value())); \
	} \
	template <typename A, typename B> \
		requires __builtin_num<B> or is_uiwv_v<B> \
	constexpr fwv<A> operator op(fwv<A> l, B r) \
	{ \
		return __float_apply<__op::tag>(l.value(), static_cast<A>(__raw(r))); \
	} \
	template <typename A, typename B> \
		requires __builtin_num<A> or is_uiwv_v<A> \
	constexpr fwv<B> operator op(A l, fwv<B> r) \
	{ \
		return __float_apply<__op::tag>(static_cast<B>(__raw(l)), r.value()); \
	}

	AGLET_FWV_BINOP(+, add)
	AGLET_FWV_BINOP(-, sub)
	AGLET_FWV_BINOP(*, mul)
	AGLET_FWV_BINOP(/, div)
	AGLET_FWV_BINOP(%, rem)
#undef AGLET_FWV_BINOP

	template <typename A, typename B>
	constexpr bool operator==(fwv<A> l, fwv<B> r) { return l.value() == r.value(); }

	template <typename A, typename B>
	constexpr std::partial_ordering operator<=>(fwv<A> l, fwv<B> r) { return l.value() <=> r.value(); }

	template <typename A, typename B>
		requires __builtin_num<B> or is_uiwv_v<B>
	constexpr bool operator==(fwv<A> l, B r) { return l.value() == static_cast<A>(__raw(r)); }

	template <typename A, typename B>
		requires __builtin_num<B> or is_uiwv_v<B>
	constexpr std::partial_ordering operator<=>(fwv<A> l, B r) { return l.value() <=> static_cast<A>(__raw(r)); }

	template <typename T>
	std::ostream& operator<<(std::ostream& os, uiwv<T> v) { return os << std::format("{}", v); }

	template <typename T>
	std::ostream& operator<<(std::ostream& os, fwv<T> v) { return os << std::format("{}", v); }
}

using u8 = aglet_impl::uiwv<unsigned char>;
using u16 = aglet_impl::uiwv<unsigned short>;
using u32 = aglet_impl::uiwv<unsigned int>;
using u64 = aglet_impl::uiwv<unsigned long long>;
using u128 = aglet_impl::uiwv<std::_Unsigned128>;
using usize = aglet_impl::uiwv<uintptr_t>;

using i8 = aglet_impl::uiwv<signed char>;
using i16 = aglet_impl::uiwv<short>;
using i32 = aglet_impl::uiwv<int>;
using i64 = aglet_impl::uiwv<long long>;
using i128 = aglet_impl::uiwv<std::_Signed128>;
using isize = aglet_impl::uiwv<intptr_t>;

using f32 = aglet_impl::fwv<float>;
using f64 = aglet_impl::fwv<double>;

#define let const auto
#define let_mut auto
#define fn auto
#define loop while (true)
#define use using namespace
template<typename T>
class Vec
{
	class __iterator
	{
		T* _Ptr;
	public:
		explicit __iterator(T* ptr) : _Ptr(ptr) {}

		T& operator*() const { return *_Ptr; }
		__iterator& operator++() { ++_Ptr; return *this; }
		bool operator!=(const __iterator& other) const { return _Ptr != other._Ptr; }
	};

	class __const_iterator
	{
		const T* _Ptr;
	public:
		explicit __const_iterator(const T* ptr) : _Ptr(ptr) {}

		const T& operator*() const { return *_Ptr; }
		__const_iterator& operator++() { ++_Ptr; return *this; }
		bool operator!=(const __const_iterator& other) const { return _Ptr != other._Ptr; }
	};

private:
	T* _Begin = nullptr;
	size_t _Elems = 0;
	size_t _Cap = 0;

	inline size_t Capacity() const
	{
		return _Cap;
	}

	void Resize(size_t MinCap)
	{
		if (_Cap >= MinCap) return;
		size_t NewCap = (_Cap == 0) ? 4 : _Cap * 2;
		if (NewCap < MinCap) NewCap = MinCap;

		T* NewBegin = new T[NewCap];
		for (size_t i = 0; i < _Elems; ++i)
		{
			NewBegin[i] = std::move(_Begin[i]);
		}

		delete[] _Begin;
		_Begin = NewBegin;
		_Cap = NewCap;
	}

public:
	Vec() = default;

	Vec(const std::initializer_list<T>& _List)
	{
		Resize(_List.size());
		size_t Idx = 0;
		for (const auto& Elem : _List)
		{
			_Begin[Idx++] = Elem;
		}
		_Elems = _List.size();
	}

	Vec(const Vec& Other)
	{
		if (Other._Elems > 0)
		{
			_Begin = new T[Other._Elems];
			for (size_t i = 0; i < Other._Elems; ++i)
			{
				_Begin[i] = Other._Begin[i];
			}
			_Elems = Other._Elems;
			_Cap = Other._Elems;
		}
	}

	Vec& operator=(const Vec& Other)
	{
		if (this == &Other) return *this;
		delete[] _Begin;
		_Begin = nullptr;
		_Elems = 0;
		_Cap = 0;
		if (Other._Elems > 0)
		{
			_Begin = new T[Other._Elems];
			for (size_t i = 0; i < Other._Elems; ++i)
			{
				_Begin[i] = Other._Begin[i];
			}
			_Elems = Other._Elems;
			_Cap = Other._Elems;
		}
		return *this;
	}

	Vec(Vec&& Other) noexcept
		: _Begin(Other._Begin), _Elems(Other._Elems), _Cap(Other._Cap)
	{
		Other._Begin = nullptr;
		Other._Elems = 0;
		Other._Cap = 0;
	}

	Vec& operator=(Vec&& Other) noexcept
	{
		if (this == &Other) return *this;
		delete[] _Begin;
		_Begin = Other._Begin;
		_Elems = Other._Elems;
		_Cap = Other._Cap;
		Other._Begin = nullptr;
		Other._Elems = 0;
		Other._Cap = 0;
		return *this;
	}

	~Vec()
	{
		delete[] _Begin;
	}

	T& operator[](size_t _Idx)
	{
		if (_Idx >= _Elems)
		{
			panic("out of bounds access of Vec");
		}
		return _Begin[_Idx];
	}

	const T& operator[](size_t _Idx) const
	{
		if (_Idx >= _Elems)
		{
			panic("out of bounds access of Vec");
		}
		return _Begin[_Idx];
	}

	void __AppendNoClear(const Vec<T>& _Other)
	{
		for (const T& e : _Other)
		{
			this->push(e);
		}
	}

	static Vec<T> New()
	{
		return Vec<T>{};
	}

	static Vec<T> from(const std::initializer_list<T>& _List)
	{
		return Vec<T>(_List);
	}

	__iterator begin() { return __iterator(_Begin); }
	__iterator end() { return __iterator(_Begin + _Elems); }
	__const_iterator begin() const { return __const_iterator(_Begin); }
	__const_iterator end() const { return __const_iterator(_Begin + _Elems); }

	usize len() const { return _Elems; }

	void clear()
	{
		delete[] _Begin;
		_Begin = nullptr;
		_Elems = 0;
		_Cap = 0;
	}

	void append(Vec<T>& _Other)
	{
		for (const T& e : _Other)
		{
			this->push(e);
		}
		_Other.clear();
	}

	void push(const T& _Elem)
	{
		Resize(_Elems + 1);
		_Begin[_Elems] = _Elem;
		_Elems++;
	}

	void reverse()
	{
		if (_Elems < 2) return;
		for (size_t i = 0, j = _Elems - 1; i < j; ++i, --j)
		{
			T tmp = std::move(_Begin[i]);
			_Begin[i] = std::move(_Begin[j]);
			_Begin[j] = std::move(tmp);
		}
	}
};


class String;
class SplitWhitespace;
class ParseError;

template<typename T, typename E>
class Result;

class str
{
	const char* _Chars = nullptr;
	const u32* _Wide = nullptr;
	size_t _Len = 0;

	constexpr unsigned __raw_at(size_t i) const
	{
		return _Chars ? static_cast<unsigned char>(_Chars[i]) : _Wide[i].value();
	}

	constexpr str __sub(size_t from, size_t to) const
	{
		str ret;
		ret._Chars = _Chars ? _Chars + from : nullptr;
		ret._Wide = _Wide ? _Wide + from : nullptr;
		ret._Len = to - from;
		return ret;
	}

	static constexpr bool __is_space(unsigned c)
	{
		return c == ' ' or (c >= '\t' and c <= '\r');
	}

public:
	class __iterator
	{
		const str* _Str;
		size_t _Idx;
	public:
		constexpr __iterator(const str* s, size_t idx) : _Str(s), _Idx(idx) {}

		constexpr u32 operator*() const { return _Str->__raw_at(_Idx); }
		constexpr __iterator& operator++() { ++_Idx; return *this; }
		constexpr bool operator!=(const __iterator& other) const { return _Idx != other._Idx; }
	};

	constexpr str() = default;
	constexpr str(const char* s) : _Chars(s), _Len(s ? std::char_traits<char>::length(s) : 0) {}
	constexpr str(const char* s, size_t len) : _Chars(s), _Len(len) {}

	str(const String& s);

	constexpr usize len() const { return _Len; }

	constexpr bool is_empty() const { return _Len == 0; }

	constexpr u32 operator[](size_t idx) const
	{
		if (idx >= _Len)
		{
			panic("out of bounds access of str");
		}
		return __raw_at(idx);
	}

	constexpr __iterator begin() const { return __iterator(this, 0); }
	constexpr __iterator end() const { return __iterator(this, _Len); }

	constexpr str trim_start() const
	{
		size_t start = 0;
		while (start < _Len and __is_space(__raw_at(start))) ++start;
		return __sub(start, _Len);
	}

	constexpr str trim_end() const
	{
		size_t end = _Len;
		while (end > 0 and __is_space(__raw_at(end - 1))) --end;
		return __sub(0, end);
	}

	constexpr str trim() const
	{
		return trim_start().trim_end();
	}

	SplitWhitespace split_whitespace() const;

	template<typename T>
	Result<T, ParseError> parse() const;

	friend class SplitWhitespace;

	constexpr bool eq_ignore_ascii_case(str other) const
	{
		if (_Len != other._Len) return false;
		for (size_t i = 0; i < _Len; ++i)
		{
			unsigned a = __raw_at(i);
			unsigned b = other.__raw_at(i);
			if (a >= 'A' and a <= 'Z') a += 'a' - 'A';
			if (b >= 'A' and b <= 'Z') b += 'a' - 'A';
			if (a != b) return false;
		}
		return true;
	}

	friend constexpr bool __str_eq(str a, str b)
	{
		if (a._Len != b._Len) return false;
		for (size_t i = 0; i < a._Len; ++i)
		{
			if (a.__raw_at(i) != b.__raw_at(i)) return false;
		}
		return true;
	}

	String to_string() const;

	std::string __bytes() const
	{
		std::string out;
		out.reserve(_Len);
		for (size_t i = 0; i < _Len; ++i)
		{
			out.push_back(static_cast<char>(__raw_at(i)));
		}
		return out;
	}
};

inline constexpr bool operator==(str a, str b)
{
	return __str_eq(a, b);
}

class String
{
	friend class str;

	class __iterator
	{
		u32* _Ptr;
	public:
		explicit __iterator(u32* ptr) : _Ptr(ptr) {}

		u32& operator*() const { return *_Ptr; }
		__iterator& operator++() { ++_Ptr; return *this; }
		bool operator!=(const __iterator& other) const { return _Ptr != other._Ptr; }
	};

	class __const_iterator
	{
		const u32* _Ptr;
	public:
		explicit __const_iterator(const u32* ptr) : _Ptr(ptr) {}

		const u32& operator*() const { return *_Ptr; }
		__const_iterator& operator++() { ++_Ptr; return *this; }
		bool operator!=(const __const_iterator& other) const { return _Ptr != other._Ptr; }
	};

private:
	u32* _Begin = nullptr;
	size_t _Elems = 0;
	size_t _Cap = 0;

	inline size_t Capacity() const
	{
		return _Cap;
	}

	void Resize(size_t MinCap)
	{
		if (_Cap >= MinCap) return;
		size_t NewCap = (_Cap == 0) ? 4 : _Cap * 2;
		if (NewCap < MinCap) NewCap = MinCap;

		u32* NewBegin = new u32[NewCap];
		for (size_t i = 0; i < _Elems; ++i)
		{
			NewBegin[i] = std::move(_Begin[i]);
		}

		delete[] _Begin;
		_Begin = NewBegin;
		_Cap = NewCap;
	}

public:
	String() = default;

	String(const std::initializer_list<u32>& _List)
	{
		Resize(_List.size());
		size_t Idx = 0;
		for (const auto& Elem : _List)
		{
			_Begin[Idx++] = Elem;
		}
		_Elems = _List.size();
	}

	String(const std::initializer_list<u8>& _List)
	{
		Resize(_List.size());
		size_t Idx = 0;
		for (const auto& Elem : _List)
		{
			_Begin[Idx++] = Elem;
		}
		_Elems = _List.size();
	}

	explicit String(str _String)
	{
		const size_t Len = _String.len();
		Resize(Len);
		size_t Idx = 0;
		for (const u32 c : _String)
		{
			_Begin[Idx++] = c;
		}
		_Elems = Len;
	}

	String(const char*) = delete;

	String(const String& Other)
	{
		if (Other._Elems > 0)
		{
			_Begin = new u32[Other._Elems];
			for (size_t i = 0; i < Other._Elems; ++i)
			{
				_Begin[i] = Other._Begin[i];
			}
			_Elems = Other._Elems;
			_Cap = Other._Elems;
		}
	}

	String& operator=(const String& Other)
	{
		if (this == &Other) return *this;
		delete[] _Begin;
		_Begin = nullptr;
		_Elems = 0;
		_Cap = 0;
		if (Other._Elems > 0)
		{
			_Begin = new u32[Other._Elems];
			for (size_t i = 0; i < Other._Elems; ++i)
			{
				_Begin[i] = Other._Begin[i];
			}
			_Elems = Other._Elems;
			_Cap = Other._Elems;
		}
		return *this;
	}

	String(String&& Other) noexcept
		: _Begin(Other._Begin), _Elems(Other._Elems), _Cap(Other._Cap)
	{
		Other._Begin = nullptr;
		Other._Elems = 0;
		Other._Cap = 0;
	}

	String& operator=(String&& Other) noexcept
	{
		if (this == &Other) return *this;
		delete[] _Begin;
		_Begin = Other._Begin;
		_Elems = Other._Elems;
		_Cap = Other._Cap;
		Other._Begin = nullptr;
		Other._Elems = 0;
		Other._Cap = 0;
		return *this;
	}

	~String()
	{
		delete[] _Begin;
	}

	u32& operator[](size_t _Idx)
	{
		if (_Idx >= _Elems)
		{
			panic("out of bounds access of String");
		}
		return _Begin[_Idx];
	}

	const u32& operator[](size_t _Idx) const
	{
		if (_Idx >= _Elems)
		{
			panic("out of bounds access of String");
		}
		return _Begin[_Idx];
	}

	void __AppendNoClear(const String& _Other)
	{
		for (const u32& e : _Other)
		{
			this->push(e);
		}
	}

	static String New()
	{
		return String{};
	}

	static String from(const std::initializer_list<u32>& _List)
	{
		return String(_List);
	}

	static String from(const std::initializer_list<u8>& _List)
	{
		return String(_List);
	}

	static String from(str s)
	{
		return String(s);
	}

	__iterator begin() { return __iterator(_Begin); }
	__iterator end() { return __iterator(_Begin + _Elems); }
	__const_iterator begin() const { return __const_iterator(_Begin); }
	__const_iterator end() const { return __const_iterator(_Begin + _Elems); }

	usize len() const { return _Elems; }

	void clear()
	{
		delete[] _Begin;
		_Begin = nullptr;
		_Elems = 0;
		_Cap = 0;
	}

	void append(String& _Other)
	{
		for (const u32& e : _Other)
		{
			this->push(e);
		}
		_Other.clear();
	}

	void push(const u32& _Elem)
	{
		Resize(_Elems + 1);
		_Begin[_Elems] = _Elem;
		_Elems++;
	}

	void reverse()
	{
		if (_Elems < 2) return;
		for (size_t i = 0, j = _Elems - 1; i < j; ++i, --j)
		{
			u32 tmp = std::move(_Begin[i]);
			_Begin[i] = std::move(_Begin[j]);
			_Begin[j] = std::move(tmp);
		}
	}

	String trim_start() const
	{
		size_t start = 0;

		while (start < _Elems)
		{
			const auto& c = _Begin[start];
			if (c <= 255 && std::isblank(static_cast<unsigned char>(c)))
			{
				++start;
			}
			else
			{
				break;
			}
		}

		String ret;
		for (size_t i = start; i < _Elems; ++i)
		{
			ret.push(_Begin[i]);
		}
		return ret;
	}

	String trim_end() const
	{
		size_t end = _Elems;

		while (end > 0)
		{
			const auto& c = _Begin[end - 1];
			if (c <= 255 && std::isblank(static_cast<unsigned char>(c)))
			{
				--end;
			}
			else
			{
				break;
			}
		}

		String ret;
		for (size_t i = 0; i < end; ++i)
		{
			ret.push(_Begin[i]);
		}
		return ret;
	}

	String trim()
	{
		return trim_start().trim_end();
	}

	bool eq_ignore_ascii_case(str s) const
	{
		return as_str().eq_ignore_ascii_case(s);
	}

	str as_str() const
	{
		return str(*this);
	}

	SplitWhitespace split_whitespace() const&;

	SplitWhitespace split_whitespace() && = delete;

	template<typename T>
	Result<T, ParseError> parse() const;

	bool is_empty() const
	{
		return not _Elems;
	}
};

inline str::str(const String& s) : _Wide(s._Begin), _Len(s._Elems) {}

inline String str::to_string() const
{
	return String(*this);
}

namespace aglet_impl
{
	template<typename T>
	struct __ok
	{
		T _Value;
	};

	template<typename E>
	struct __err
	{
		E _Error;
	};
}

template<typename T, typename E>
class Result
{
	T _Value;
	E _Error;
	bool _IsOk;
public:
	explicit Result(T t, E e, bool o)
	{
		_Value = t;
		_Error = e;
		_IsOk = o;
	}

	template<typename U>
		requires std::is_convertible_v<U, T>
	Result(aglet_impl::__ok<U> ok) : Result(T(std::move(ok._Value)), E{}, true) {}

	template<typename F>
		requires std::is_convertible_v<F, E>
	Result(aglet_impl::__err<F> err) : Result(T{}, E(std::move(err._Error)), false) {}
	bool is_ok() const
	{
		return _IsOk;
	}

	bool is_err() const
	{
		return not _IsOk;
	}

	bool operator==(Result<T, E> Other)
	{
		return (Other._IsOk == this->_IsOk) and 
			   ((Other._Value == this->_Value) and _IsOk) or 
			   ((Other._Error == this->_Error) and not _IsOk);
	}

	Result<T, E> map(std::function<T(T)> Fn) const
	{
		if (is_ok())
		{
			return Result<T, E>(Fn(_Value), _Error, true);
		}
		return *this;
	}

	Result<T, E> map_err(std::function<E(E)> Fn) const
	{
		if (is_err())
		{
			return Result<T, E>(_Value, Fn(_Error), false);
		}
		return *this;
	}

	template<typename V>
	Result<V, E> and_then(std::function<Result<V, E>(T)> Fn) const
	{
		if (is_ok())
		{
			return Fn(_Value);
		}
		return Result<V, E>(V{}, _Error, false);
	}

	T expect(str msg) const
	{
		if (is_err()) aglet_impl::__panic(msg.__bytes());
		return _Value;
	}

	template<typename V>
	Result<V, E> or_else(std::function<Result<V, E>(T)> Fn) const
	{
		if (is_err())
		{
			return Fn(_Error);
		}
		return Result<V, E>(V{}, _Error, true);
	}

	T unwrap() const
	{
		if (is_err())
		{
			panic("unwrap called on an Err");
		}
		return _Value;
	}

	E unwrap_err() const
	{
		if (is_ok())
		{
			panic("unwrap_err called on an Ok");
		}
		return _Error;
	}
};

template<typename T, typename E>
Result<T, E> Ok(T t)
{
	return Result<T, E>(t, E{}, true);
}

template<typename T, typename E>
Result<T, E> Err(E e)
{
	return Result<T, E>(T{}, e, false);
}

template<typename T>
aglet_impl::__ok<T> Ok(T t)
{
	return { std::move(t) };
}

template<typename E>
aglet_impl::__err<E> Err(E e)
{
	return { std::move(e) };
}

template<typename T>
class Option
{
	T _Value;
	bool _IsSome;
public:
	constexpr Option() : _Value{}, _IsSome(false) {}

	constexpr explicit Option(T t, bool o) : _Value(std::move(t)), _IsSome(o) {}

	bool is_some() const
	{
		return _IsSome;
	}

	bool is_none() const
	{
		return not _IsSome;
	}

	Option<const T&> as_ref() const
	{
		return _Value;
	}

	Option<T&> as_ref_mut()
	{
		return _Value;
	}

	T expect(str msg) const
	{
		if (is_none()) aglet_impl::__panic(msg.__bytes());
		return _Value;
	}

	bool operator==(Option<T> Other)
	{
		return (Other._IsSome == this->_IsSome) and
			((Other._Value == this->_Value) and _IsSome);
	}

	T unwrap() const
	{
		if (is_none())
		{
			panic("unwrap called on a None");
		}
		return _Value;
	}

	T unwrap_or(T _Extra) const
	{
		if (is_none())
		{
			return _Extra;
		}
		return _Value;
	}
};

template<>
class Option<void>
{
	bool _IsSome;
public:
	constexpr Option() : _IsSome(false) {}

	constexpr explicit Option(bool o) : _IsSome(o) {}

	bool is_some() const
	{
		return _IsSome;
	}

	bool is_none() const
	{
		return not _IsSome;
	}

	bool operator==(Option<void> Other)
	{
		return (Other._IsSome == this->_IsSome);
	}
};

template<typename T>
Option<T> Some(T t)
{
	return Option(t, true);
}

template<typename T>
Option<T> Some()
{
	return Option(T{}, true);
}

template<typename T>
inline const Option<T> None = Option<T>();

template<>
Option<void> Some<void>();

template<>
inline const Option<void> None<void> = Option<void>(false);

class SplitWhitespace
{
	str _Rest;

public:
	struct __sentinel {};
	class __iterator;

	constexpr explicit SplitWhitespace(str s) : _Rest(s) {}

	Option<str> next()
	{
		const size_t len = _Rest._Len;
		size_t i = 0;
		while (i < len and str::__is_space(_Rest.__raw_at(i))) ++i;
		const size_t start = i;
		while (i < len and not str::__is_space(_Rest.__raw_at(i))) ++i;

		if (i == start)
		{
			_Rest = _Rest.__sub(len, len);
			return Option<str>();
		}

		const str word = _Rest.__sub(start, i);
		_Rest = _Rest.__sub(i, len);
		return Option<str>(word, true);
	}

	__iterator begin() const;
	__sentinel end() const { return {}; }

	template<typename C = Vec<str>>
	C collect() const
	{
		C out;
		SplitWhitespace rest = *this;
		for (Option<str> word = rest.next(); word.is_some(); word = rest.next())
		{
			out.push(word.unwrap());
		}
		return out;
	}
};

class SplitWhitespace::__iterator
{
	SplitWhitespace _State;
	Option<str> _Cur;
public:
	explicit __iterator(SplitWhitespace state) : _State(state), _Cur(_State.next()) {}

	str operator*() const { return _Cur.unwrap(); }
	__iterator& operator++() { _Cur = _State.next(); return *this; }
	bool operator!=(__sentinel) const { return _Cur.is_some(); }
};

inline SplitWhitespace::__iterator SplitWhitespace::begin() const
{
	return __iterator(*this);
}

inline SplitWhitespace str::split_whitespace() const
{
	return SplitWhitespace(*this);
}

inline SplitWhitespace String::split_whitespace() const&
{
	return as_str().split_whitespace();
}

enum class ParseErrorKind
{
	Empty,
	InvalidDigit,
	PosOverflow,
	NegOverflow,
	Invalid,
};

class ParseError
{
	ParseErrorKind _Kind = ParseErrorKind::Empty;
	const char* _Msg = "";

public:
	constexpr ParseError() = default;
	constexpr ParseError(ParseErrorKind kind, const char* msg) : _Kind(kind), _Msg(msg) {}

	constexpr ParseErrorKind kind() const { return _Kind; }
	constexpr str description() const { return _Msg; }

	friend constexpr bool operator==(const ParseError& a, const ParseError& b) { return a._Kind == b._Kind; }
};

namespace std
{
	template<>
	struct formatter<ParseError, char> : formatter<string_view, char>
	{
		template<typename FormatContext>
		auto format(const ParseError& e, FormatContext& ctx) const
		{
			return formatter<string_view, char>::format(e.description().__bytes(), ctx);
		}
	};
}

namespace aglet_impl
{
	template<typename T>
	struct __raw_type { using type = T; };

	template<typename T>
	struct __raw_type<uiwv<T>> { using type = T; };

	template<typename T>
	struct __raw_type<fwv<T>> { using type = T; };

	template<typename T>
	inline constexpr bool __is_char_v = std::is_same_v<T, char> or std::is_same_v<T, wchar_t>
		or std::is_same_v<T, char8_t> or std::is_same_v<T, char16_t> or std::is_same_v<T, char32_t>;

	inline const char* __int_error_message(ParseErrorKind kind)
	{
		switch (kind)
		{
		case ParseErrorKind::Empty: return "cannot parse integer from empty string";
		case ParseErrorKind::PosOverflow: return "number too large to fit in target type";
		case ParseErrorKind::NegOverflow: return "number too small to fit in target type";
		default: return "invalid digit found in string";
		}
	}

	template<typename R>
	bool __parse_int(str s, R& out, ParseErrorKind& err)
	{
		const size_t n = s.len();
		if (n == 0)
		{
			err = ParseErrorKind::Empty;
			return false;
		}

		size_t i = 0;
		bool neg = false;
		if (s[0] == '+')
		{
			i = 1;
		}
		else if (s[0] == '-' and __is_signed_v<R>)
		{
			neg = true;
			i = 1;
		}
		if (i == n)
		{
			err = ParseErrorKind::InvalidDigit;
			return false;
		}

		const R max = (std::numeric_limits<R>::max)();
		const R min = (std::numeric_limits<R>::min)();
		R value = R(0);
		for (; i < n; ++i)
		{
			const unsigned c = s[i].value();
			if (c < '0' or c > '9')
			{
				err = ParseErrorKind::InvalidDigit;
				return false;
			}
			const R d = static_cast<R>(c - '0');
			if (neg)
			{
				if (value < static_cast<R>((min + d) / R(10)))
				{
					err = ParseErrorKind::NegOverflow;
					return false;
				}
				value = static_cast<R>(value * R(10) - d);
			}
			else
			{
				if (value > static_cast<R>((max - d) / R(10)))
				{
					err = ParseErrorKind::PosOverflow;
					return false;
				}
				value = static_cast<R>(value * R(10) + d);
			}
		}
		out = value;
		return true;
	}

	template<typename F>
	bool __parse_float(str s, F& out, ParseErrorKind& err)
	{
		const std::string bytes = s.__bytes();
		if (bytes.empty())
		{
			err = ParseErrorKind::Empty;
			return false;
		}

		const char* first = bytes.data();
		const char* const last = first + bytes.size();
		if (*first == '+')
		{
			++first;
			if (first == last or *first == '-' or *first == '+')
			{
				err = ParseErrorKind::Invalid;
				return false;
			}
		}
		if (bytes.find('(') != std::string::npos)
		{
			err = ParseErrorKind::Invalid;
			return false;
		}

		F value{};
		const auto [ptr, ec] = std::from_chars(first, last, value, std::chars_format::general);
		if (ptr != last or (ec != std::errc{} and ec != std::errc::result_out_of_range))
		{
			err = ParseErrorKind::Invalid;
			return false;
		}
		if (ec == std::errc::result_out_of_range)
		{
			if constexpr (std::is_same_v<F, float>)
			{
				value = std::strtof(bytes.c_str(), nullptr);
			}
			else
			{
				value = static_cast<F>(std::strtod(bytes.c_str(), nullptr));
			}
		}
		out = value;
		return true;
	}
}

template<typename T>
Result<T, ParseError> str::parse() const
{
	using R = typename aglet_impl::__raw_type<T>::type;
	ParseErrorKind kind{};

	if constexpr ((aglet_impl::is_uiwv_v<T> or aglet_impl::__int_like<T>) and not aglet_impl::__is_char_v<R>)
	{
		R value{};
		if (aglet_impl::__parse_int(*this, value, kind))
		{
			return Ok(T(value));
		}
		return Err(ParseError(kind, aglet_impl::__int_error_message(kind)));
	}
	else if constexpr (aglet_impl::is_fwv_v<T> or std::is_floating_point_v<T>)
	{
		R value{};
		if (aglet_impl::__parse_float(*this, value, kind))
		{
			return Ok(T(value));
		}
		return Err(ParseError(kind, kind == ParseErrorKind::Empty
			? "cannot parse float from empty string"
			: "invalid float literal"));
	}
	else if constexpr (std::is_same_v<T, bool>)
	{
		if (*this == "true") return Ok(true);
		if (*this == "false") return Ok(false);
		return Err(ParseError(ParseErrorKind::Invalid, "provided string was not `true` or `false`"));
	}
	else
	{
		static_assert(sizeof(T) == 0, "parse<T>() supports integers, floats and bool");
	}
}

template<typename T>
Result<T, ParseError> String::parse() const
{
	return as_str().parse<T>();
}

namespace aglet_impl
{
	inline std::string __u128_to_string(std::_Unsigned128 v)
	{
		char buf[40];
		char* p = buf + sizeof(buf);
		do
		{
			*--p = static_cast<char>('0' + static_cast<unsigned>(v % 10u));
			v /= 10u;
		} while (v != 0u);
		return std::string(p, buf + sizeof(buf));
	}

	template<typename F>
	std::string __float_display(F v)
	{
		if (v != v) return "NaN";
		if (v == std::numeric_limits<F>::infinity()) return "inf";
		if (v == -std::numeric_limits<F>::infinity()) return "-inf";

		char buf[64];
		const auto r = std::to_chars(buf, buf + sizeof(buf), v, std::chars_format::scientific);
		const std::string_view sci(buf, static_cast<size_t>(r.ptr - buf));

		std::string out;
		size_t i = 0;
		if (sci[0] == '-')
		{
			out.push_back('-');
			i = 1;
		}
		const size_t e = sci.find('e');
		std::string digits;
		for (; i < e; ++i)
		{
			if (sci[i] != '.') digits.push_back(sci[i]);
		}
		const long long point = std::stoll(std::string(sci.substr(e + 1))) + 1;
		const long long count = static_cast<long long>(digits.size());

		if (point <= 0)
		{
			out += "0.";
			out.append(static_cast<size_t>(-point), '0');
			out += digits;
		}
		else if (point >= count)
		{
			out += digits;
			out.append(static_cast<size_t>(point - count), '0');
		}
		else
		{
			out.append(digits, 0, static_cast<size_t>(point));
			out.push_back('.');
			out.append(digits, static_cast<size_t>(point));
		}
		return out;
	}

	inline std::string __i128_to_string(std::_Signed128 v)
	{
		if (v < 0)
		{
			return "-" + __u128_to_string(std::_Unsigned128{} - static_cast<std::_Unsigned128>(v));
		}
		return __u128_to_string(static_cast<std::_Unsigned128>(v));
	}
}

namespace std
{
	template<typename T>
		requires is_integral_v<T>
	struct formatter<aglet_impl::uiwv<T>, char> : formatter<T, char>
	{
		template<typename FormatContext>
		auto format(const aglet_impl::uiwv<T>& v, FormatContext& ctx) const
		{
			return formatter<T, char>::format(v.value(), ctx);
		}
	};

	template<typename T>
	struct formatter<aglet_impl::fwv<T>, char>
	{
		formatter<T, char> _Std;
		bool _Display = false;

		template<typename ParseContext>
		constexpr typename ParseContext::iterator parse(ParseContext& ctx)
		{
			auto it = ctx.begin();
			const auto end = ctx.end();
			if (it == end or *it == '}')
			{
				_Display = true;
				return it;
			}

			auto close = it;
			bool precision = false;
			while (close != end and *close != '}')
			{
				if (*close == '.' and close + 1 != end and close[1] >= '0' and close[1] <= '9')
				{
					precision = true;
				}
				++close;
			}
			const char last = close == it ? char{} : close[-1];
			if (precision and last >= '0' and last <= '9' and close - it < 60)
			{
				char spec[64]{};
				size_t n = 0;
				for (auto p = it; p != close; ++p)
				{
					spec[n++] = *p;
				}
				spec[n++] = 'f';
				spec[n++] = '}';
				basic_format_parse_context<char> fixed(string_view(spec, n));
				_Std.parse(fixed);
				return close;
			}
			return _Std.parse(ctx);
		}

		template<typename FormatContext>
		auto format(const aglet_impl::fwv<T>& v, FormatContext& ctx) const
		{
			if (_Display)
			{
				const string s = aglet_impl::__float_display(v.value());
				return copy(s.begin(), s.end(), ctx.out());
			}
			return _Std.format(v.value(), ctx);
		}
	};

	template<>
	struct formatter<u128, char> : formatter<string_view, char>
	{
		template<typename FormatContext>
		auto format(const u128& v, FormatContext& ctx) const
		{
			return formatter<string_view, char>::format(aglet_impl::__u128_to_string(v.value()), ctx);
		}
	};

	template<>
	struct formatter<i128, char> : formatter<string_view, char>
	{
		template<typename FormatContext>
		auto format(const i128& v, FormatContext& ctx) const
		{
			return formatter<string_view, char>::format(aglet_impl::__i128_to_string(v.value()), ctx);
		}
	};

	template<>
	struct formatter<str, char> : formatter<string_view, char>
	{
		template<typename FormatContext>
		auto format(const str& s, FormatContext& ctx) const
		{
			return formatter<string_view, char>::format(s.__bytes(), ctx);
		}
	};

	template<>
	struct formatter<String, char> : formatter<string_view, char>
	{
		template<typename FormatContext>
		auto format(const String& s, FormatContext& ctx) const
		{
			string bytes;
			bytes.reserve(s.len());
			for (const u32 c : s)
			{
				bytes.push_back(static_cast<char>(c));
			}
			return formatter<string_view, char>::format(bytes, ctx);
		}
	};

	template<typename V>
		requires formattable<V, char>
	struct formatter<Vec<V>, char> : formatter<string_view, char>
	{
		template<typename FormatContext>
		auto format(const Vec<V>& v, FormatContext& ctx) const
		{
			string out = "{ ";
			bool first = true;
			for (const auto& e : v)
			{
				if (!first)
				{
					out += ", ";
				}
				first = false;
				format_to(back_inserter(out), "{}", e);
			}
			out += " }";
			return formatter<string_view, char>::format(out, ctx);
		}
	};
}

#undef stdout
#undef stdin

namespace std
{
	namespace io
	{
		using Error = Option<i32>;

		class Stdout
		{
		public:
			Result<u8, Error> flush()
			{
				auto r = fflush(__acrt_iob_func(1));
				if (r)
				{
					return Err(Some<i32>(r));
				}
				return Ok(0);
			}
		};

		class Stdin
		{
		public:
			Result<usize, Error> read_line(String& buf)
			{
				try
				{
					std::string tmp;
					getline(std::cin, tmp);
					buf = buf.from(tmp.c_str());
					return Ok(buf.len());
				}
				catch (...)
				{
					return Err(Some<i32>(-1));
				}
			}
		};

		Stdout stdout();
		Stdin stdin();
	}
}

#pragma warning(push)
#pragma warning(disable : 4455)
static String operator"" to_string(const char* s, size_t n)
{
	return String::from(str(s, n));
}

#define AGLET_MAKE_UIOP(t) static t operator"" r##t(unsigned long long v) \
{ 	return t{ v }; }

AGLET_MAKE_UIOP(u8)
AGLET_MAKE_UIOP(u16)
AGLET_MAKE_UIOP(u32)
AGLET_MAKE_UIOP(u64)
AGLET_MAKE_UIOP(u128)
AGLET_MAKE_UIOP(usize)

AGLET_MAKE_UIOP(i8)
AGLET_MAKE_UIOP(i16)
AGLET_MAKE_UIOP(i32)
AGLET_MAKE_UIOP(i64)
AGLET_MAKE_UIOP(isize)

#define AGLET_MAKE_FOP(t) static t operator"" r##t(long double v) \
{ 	return t{ v }; }

AGLET_MAKE_FOP(f32)
AGLET_MAKE_FOP(f64)

#pragma warning(pop)

namespace aglet_impl
{
	template<typename... Ts>
	String __format(std::format_string<Ts...> fmt, Ts&&... args)
	{
		const std::string bytes = std::format(fmt, std::forward<Ts>(args)...);
		String ret = String::New();
		for (const char c : bytes)
		{
			ret.push(static_cast<unsigned char>(c));
		}
		return ret;
	}
}

#define format(...) ::aglet_impl::__format(__VA_ARGS__)