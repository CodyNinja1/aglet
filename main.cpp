#include "lib/aglet.h"
#include <accountssettingspaneinterop.h>

fn main() -> u32
{
	let_mut a = Vec<u8>::New();
	a.push(6);
	a.push(9);

	let b = Vec<u128>::from({ 5, 6, 7 });
	// b.push(8);

	println("Hello, rust! (???)");
	println("{}, {}", a, a[0]);
}