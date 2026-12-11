#include "lib/aglet.h"

fn main() -> u32
{
	let good_result = Ok<i32, i32>(10);
	let bad_result = Err<i32, i32>(10);

	let good_result2 = good_result.map([](i32 a) { return a + 1; });
	let bad_result2 = bad_result.map_err([](i32 a) { return a - 1; });

	println("{}", good_result2 == Ok<i32, i32>(11));
	println("{}", bad_result2 == Err<i32, i32>(9));

	let good_result3 = good_result2.and_then<bool>([](i32 a) { return Ok<bool, i32>(a == 11); });
	println("{}", good_result3 == Ok<bool, i32>(true));

	let bad_result3 = bad_result2.or_else<i32>([](i32 a) { return Ok<i32, i32>(a + 20); });
	println("{}", bad_result3 == Ok<i32, i32>(29));

	let final_awesome_result = good_result.unwrap();
	println("{}", final_awesome_result);
}