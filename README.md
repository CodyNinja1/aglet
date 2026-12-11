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

	println("Hello, rust! (???)");
}
```
