#define DEFINE_STD
#include "aglet.h"

namespace aglet_impl
{
	void __raw_print(const char* c)
	{
		fwrite(c, sizeof(const char), strlen(c), __acrt_iob_func(1));
	}

	void __raw_print(const __internal_str& s)
	{
		for (const auto& c : s)
		{
			putchar(c);
		}
	}

	void __panic(const char* c)
	{
		__raw_print(c);
		__raw_print("\n");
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