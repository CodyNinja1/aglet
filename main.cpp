#include "lib/aglet.h"
use std;

fn main() -> u32
{
	loop
	{
		print("> ");
		io::stdout().flush().expect("Failed to flush stdout");

		let_mut input = String::New();
		if (io::stdin().read_line(input).is_err())
		{
			println("Error reading input. Please try again.");
			continue;
		}

		let trimmed = input.trim();
		if (trimmed.eq_ignore_ascii_case("quit") || trimmed.eq_ignore_ascii_case("exit"))
		{
			println("Goodbye!");
			break;
		}

		if (trimmed.is_empty())
		{
			continue;
		}

		println("{}", trimmed);
	}
}