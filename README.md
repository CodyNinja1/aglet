# aglet
when like rust but want c++ (wip, windows only, visual studio)

## example
```cpp
#include "lib/aglet.h"

fn main() -> u32
{
	let_mut a = Vec<u8>::New();
	a.push(6);
	a.push(9);

	let b = Vec<u128>::from({ 5, 6, 7 });
	// you can't, b is const
	// b.push(8);

	let_mut string = String::from("Hello, world!");
	let_mut Str = "Hello, world!"to_string;

	let good_result = Ok<i32, i32>(10);
	let bad_result = Err<i32, i32>(10);
	let good_result2 = good_result.map([](i32 a) { return a + 1; });
	let bad_result2 = bad_result.map_err([](i32 a) { return a - 1; });

	println("{}", good_result2 == Ok<i32, i32>(11));
	println("{}", bad_result2 == Err<i32, i32>(9));

	println("Hello, rust! (???)");
}
```
