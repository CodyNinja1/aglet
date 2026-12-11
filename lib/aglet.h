#pragma once
#include <__msvc_int128.hpp>
#include <initializer_list>
#include <stdlib.h>
#include <string>
#include <functional>
#include <iostream>

#define AGLET_STRINGIFY(v) #v
#define AGLET_TOSTRING(v) AGLET_STRINGIFY(v)
#define panic(c) ::aglet_impl::__panic("panic called at line " AGLET_TOSTRING(__LINE__) ", " __FILE__ ": " c)
#define print(c, ...) ::aglet_impl::__print(c, __VA_ARGS__);
#define println(c, ...) ::aglet_impl::__println(c, __VA_ARGS__);

using u8 = unsigned char;
using u16 = unsigned short;
using u32 = unsigned int;
using u64 = unsigned long long;
using u128 = std::_Unsigned128;
using usize = uintptr_t;

using i8 = char;
using i16 = short;
using i32 = int;
using i64 = long long;
using i128 = std::_Signed128;
using isize = intptr_t;

using f32 = float;
using f64 = double;

using str = const char* const;

#define let const auto
#define let_mut auto
#define fn auto
#define loop while (true)
#define use using namespace

namespace aglet_impl
{
	void __raw_print(const char* c);
	void __panic(const char* c);
}

// Standalone internal string buffer
class __internal_str
{
private:
	u32* _Data = nullptr;
	size_t _Size = 0;
	size_t _Cap = 0;

	void GrowTo(size_t MinCap)
	{
		if (_Cap >= MinCap) return;
		size_t NewCap = (_Cap == 0) ? 8 : _Cap * 2;
		if (NewCap < MinCap) NewCap = MinCap;

		u32* NewData = new u32[NewCap];
		if (_Data && _Size > 0)
		{
			std::memcpy(NewData, _Data, _Size * sizeof(u32));
		}
		delete[] _Data;
		_Data = NewData;
		_Cap = NewCap;
	}

public:
	__internal_str() = default;

	__internal_str(const __internal_str& Other)
	{
		if (Other._Size > 0)
		{
			_Data = new u32[Other._Size];
			std::memcpy(_Data, Other._Data, Other._Size * sizeof(u32));
			_Size = Other._Size;
			_Cap = Other._Size;
		}
	}

	__internal_str& operator=(const __internal_str& Other)
	{
		if (this == &Other) return *this;
		delete[] _Data;
		_Data = nullptr;
		_Size = 0;
		_Cap = 0;
		if (Other._Size > 0)
		{
			_Data = new u32[Other._Size];
			std::memcpy(_Data, Other._Data, Other._Size * sizeof(u32));
			_Size = Other._Size;
			_Cap = Other._Size;
		}
		return *this;
	}

	__internal_str(__internal_str&& Other) noexcept
		: _Data(Other._Data), _Size(Other._Size), _Cap(Other._Cap)
	{
		Other._Data = nullptr;
		Other._Size = 0;
		Other._Cap = 0;
	}

	__internal_str& operator=(__internal_str&& Other) noexcept
	{
		if (this == &Other) return *this;
		delete[] _Data;
		_Data = Other._Data;
		_Size = Other._Size;
		_Cap = Other._Cap;
		Other._Data = nullptr;
		Other._Size = 0;
		Other._Cap = 0;
		return *this;
	}

	~__internal_str()
	{
		delete[] _Data;
	}

	static __internal_str New()
	{
		return __internal_str{};
	}

	size_t len() const { return _Size; }
	bool empty() const { return _Size == 0; }

	const u32* begin() const { return _Data; }
	const u32* end() const { return _Data + _Size; }
	u32* begin() { return _Data; }
	u32* end() { return _Data + _Size; }

	void push(u32 ch)
	{
		GrowTo(_Size + 1);
		_Data[_Size++] = ch;
	}

	void append(const __internal_str& Other)
	{
		if (Other._Size == 0) return;
		GrowTo(_Size + Other._Size);
		std::memcpy(_Data + _Size, Other._Data, Other._Size * sizeof(u32));
		_Size += Other._Size;
	}

	// Alias so __emit_arg_at can append without clearing the source
	void __AppendNoClear(const __internal_str& Other)
	{
		append(Other);
	}

	void clear()
	{
		delete[] _Data;
		_Data = nullptr;
		_Size = 0;
		_Cap = 0;
	}

	void reverse()
	{
		if (_Size < 2) return;
		for (size_t i = 0, j = _Size - 1; i < j; ++i, --j)
		{
			u32 tmp = _Data[i];
			_Data[i] = _Data[j];
			_Data[j] = tmp;
		}
	}
};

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


class String
{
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

	String(str _String)
	{
		Resize(strlen(_String));
		for (size_t Idx = 0; Idx < strlen(_String); Idx++)
		{
			_Begin[Idx] = _String[Idx];
		}
		_Elems = strlen(_String);
	}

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
		if (strlen(s) != _Elems) return false;
		size_t i = 0;
		for (const char& c : *this)
		{
			if (tolower(c) != tolower(s[i])) return false;
			i++;
		}
		return true;
	}

	bool is_empty() const
	{
		return not _Elems;
	}
};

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
		if (is_err()) aglet_impl::__panic(msg);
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
class Option
{
	T _Value;
	bool _IsSome;
public:
	Option()
	{
		_Value = T{};
		_IsSome = false;
	}

	explicit Option(T t, bool o)
	{
		_Value = t;
		_IsSome = o;
	}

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
		if (is_none()) aglet_impl::__panic(msg);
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

template<typename T>
Option<T> Some(T t)
{
	return Option(t, true);
}

template<typename T>
constexpr Option<T> None = Option(T{}, false);

namespace aglet_impl
{
	template<typename T>
	constexpr bool is_aglet_arithmetic = std::is_integral_v<T> or std::is_same_v<T, u128> or std::is_same_v<T, i128> and not std::is_same_v<T, bool>;

	template<typename T>
	concept aglet_arithmetic = is_aglet_arithmetic<T>;

	template<typename T>
	struct __tostring_impl;

	static void __append_cstr(__internal_str& out, const char* begin, const char* end = nullptr)
	{
		if (!begin) return;
		const char* stop = end ? end : (begin + strlen(begin));
		for (const char* p = begin; p != stop; ++p)
		{
			out.push(static_cast<u32>(static_cast<unsigned char>(*p)));
		}
	}

	static void __append_str(__internal_str& out, String str)
	{
		for (const auto& c : str)
		{
			out.push(c);
		}	
	}

	template<aglet_arithmetic T>
	struct __tostring_impl<T>
	{
		static __internal_str __tostring(const T& v)
		{
			__internal_str ret = __internal_str::New();

			if (v == 0)
			{
				ret.push('0');
				return ret;
			}

			T cv = v;
			while (cv)
			{
				u8 d = static_cast<u8>(cv % 10);
				ret.push(static_cast<u32>(d + '0'));
				cv /= 10;
			}

			ret.reverse();
			return ret;
		}
	};

	template<std::floating_point U>
	struct __tostring_impl<U>
	{
		static __internal_str __tostring(const U& v)
		{
			__internal_str ret = __internal_str::New();

			std::string cs = std::to_string(v);
			for (const auto& c : cs)
			{
				ret.push(static_cast<u32>(static_cast<unsigned char>(c)));
			}

			return ret;
		}
	};

	template<>
	struct __tostring_impl<__internal_str>
	{
		static __internal_str __tostring(const __internal_str& v)
		{
			return v;
		}
	};

	template<>
	struct __tostring_impl<String>
	{
		static __internal_str __tostring(const String& v)
		{
			__internal_str ret;
			__append_str(ret, v);
			return ret;
		}
	};

	template<>
	struct __tostring_impl<bool>
	{
		static __internal_str __tostring(const bool& v)
		{
			__internal_str ret;
			__append_cstr(ret, v ? "true" : "false");
			return ret;
		}
	};

	template<>
	struct __tostring_impl<std::remove_cvref_t<str>>
	{
		static __internal_str __tostring(const str& v)
		{
			__internal_str ret;
			__append_cstr(ret, v, v + strlen(v));
			return ret;
		}
	};

	template<typename V>
	struct __tostring_impl<Vec<V>>
	{
		static __internal_str __tostring(const Vec<V>& v)
		{
			__internal_str ret = __internal_str::New();

			ret.push('{');
			ret.push(' ');

			const size_t n = v.len();
			size_t i = 0;
			for (const auto& e : v)
			{
				auto str = __tostring_impl<std::remove_cvref_t<decltype(e)>>::__tostring(e);
				ret.append(str);
				if (n > 0 && i + 1 < n)
				{
					ret.push(',');
					ret.push(' ');
				}
				++i;
			}

			ret.push(' ');
			ret.push('}');

			return ret;
		}
	};

	template <typename T>
	using arg_key_t = std::remove_cvref_t<T>;

	template <typename T>
	__internal_str __format_one(const T& val) 
	{
		return __tostring_impl<arg_key_t<T>>::__tostring(val);
	}

	template <typename Tuple, std::size_t... Is>
	bool __emit_arg_at(std::size_t target_idx, const Tuple& args_tuple, __internal_str& out, std::index_sequence<Is...>) 
	{
		bool found = false;
		(void)
			((
				Is == target_idx ? 
				(out.__AppendNoClear(__format_one(std::get<Is>(args_tuple))), found = true, true) :
				false
			) || ...);
		return found;
	}

	// const-maxxing
	inline constexpr const char* const __strchr(const char* const str, char ch)
	{
		if (!str) 
		{
			return nullptr;
		}

		for (const char* p = str; *p != '\0'; ++p) 
		{
			if (*p == ch) 
			{
				return p;
			}
		}

		if (ch == '\0') 
		{
			for (const char* p = str; ; ++p)
			{
				if (*p == '\0') 
				{
					return p;
				}
			}
		}

		return nullptr;
	}

	void __raw_print(const char* c);
	void __raw_print(const __internal_str& s);
	void __panic(const char* c);
	void __panic(const __internal_str& s);

	template <typename... Ts>
	void __print(const char* const fmt, Ts&&... args) {
		if (!fmt)
		{
			panic("null format string passed to __print");
			return;
		}

		if (__strchr(fmt, '{') == nullptr && __strchr(fmt, '}') == nullptr)
		{
			if constexpr (sizeof...(Ts) > 0)
			{
				panic("extra arguments passed to __print with no placeholders");
				return;
			}
			__raw_print(fmt);
			return;
		}

		auto args_tuple = std::forward_as_tuple(args...);
		constexpr std::size_t arg_count = sizeof...(Ts);
		std::size_t next_arg = 0;

		__internal_str buf = __internal_str::New();
		const char* lit_start = fmt;
		const char* p = fmt;

		while (*p != '\0')
		{
			if (*p == '{')
			{
				__append_cstr(buf, lit_start, p);

				if (*(p + 1) == '{')
				{
					buf.push('{');
					p += 2;
					lit_start = p;
					continue;
				}

				if (*(p + 1) == '}')
				{
					if (next_arg >= arg_count)
					{
						panic("more '{}' placeholders than arguments in __print");
						return;
					}
					if (!__emit_arg_at(next_arg, args_tuple, buf, std::make_index_sequence<arg_count>{}))
					{
						panic("failed to dispatch argument index in __print");
						return;
					}
					++next_arg;
					p += 2;
					lit_start = p;
					continue;
				}

				panic("malformed '{' in __print format string");
				return;
			}

			if (*p == '}')
			{
				__append_cstr(buf, lit_start, p);

				if (*(p + 1) == '}')
				{
					buf.push('}');
					p += 2;
					lit_start = p;
					continue;
				}

				panic("unmatched '}' in __print format string");
				return;
			}

			++p;
		}

		__append_cstr(buf, lit_start, p);

		if (next_arg != arg_count)
		{
			panic("unused arguments passed to __print");
			return;
		}

		__raw_print(buf);
	}

	template<typename... Ts>
	void __println(const char* const fmt, Ts&&... args)
	{
		__print(fmt, std::forward<Ts>(args)...);
		__raw_print("\n");
	}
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
				return (not r) ? Ok<u8, Error>(0) : Err<u8, Error>(Some(r));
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
					return Ok<usize, Error>(buf.len());
				}
				catch (...)
				{
					return Err<usize, Error>(Some(-1));
				}
			}
		};

		Stdout stdout();
		Stdin stdin();
	}
}

#pragma warning(push)
#pragma warning(disable : 4455)
static String operator"" to_string(str s, size_t)
{
	return String::from(s);
}
#pragma warning(pop)