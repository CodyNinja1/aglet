#define DEFINE_STD
#include "aglet.h"

namespace aglet_impl
{
	void __raw_print(std::string_view s)
	{
		fwrite(s.data(), sizeof(char), s.size(), __acrt_iob_func(1));
	}

	void __panic(std::string_view msg)
	{
		__raw_print(msg);
		__raw_print("\n");
		fflush(__acrt_iob_func(1));
		abort();
	}
}

namespace std
{
	namespace io
	{
		Stdout stdout()
		{
			return Stdout();
		}

		Stdin stdin()
		{
			return Stdin();
		}
	}
}

template<>
Option<void> Some<void>()
{
	return Option<void>(true);
}