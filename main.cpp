#include "lib/aglet.h"
use std;

fn evaluate(str expr) -> Result<f64, String>;
fn format_number(f64 value) -> String;

fn main() -> int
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

		let result = evaluate(trimmed);
		if (result.is_ok())
		{
			println("= {}\n", format_number(result.unwrap()));
		}
		else
		{
			println("Error: {}\n", result.unwrap_err());
		}
	}
}

fn evaluate(str expr) -> Result<f64, String>
{
	let parts = expr.split_whitespace().collect();
	if (parts.len() != 3)
	{
		return Err<f64, String>("Use the format: <number> <+|-|*|/> <number> (e.g., 8 * 4)"to_string);
	}

	let left_parsed = parts[0].parse<f64>();
	if (left_parsed.is_err())
	{
		return Err<f64, String>(format("Invalid number: '{}'", parts[0]));
	}
	let left = left_parsed.unwrap();
	let op = parts[1];
	let right_parsed = parts[2].parse<f64>();
	if (right_parsed.is_err())
	{
		return Err<f64, String>(format("Invalid number: '{}'", parts[2]));
	}
	let right = right_parsed.unwrap();

	if (not left.is_finite() or not right.is_finite())
	{
		return Err<f64, String>("Numbers must be finite."to_string);
	}

	if (op == "+") return Ok<f64, String>(left + right);
	if (op == "-") return Ok<f64, String>(left - right);
	if (op == "*") return Ok<f64, String>(left * right);
	if (op == "/")
	{
		if (right == 0.0)
		{
			return Err<f64, String>("Cannot divide by zero."to_string);
		}
		return Ok<f64, String>(left / right);
	}
	return Err<f64, String>(format("Unsupported operator: '{}'. Use +, -, *, or /.", op));
}

fn format_number(f64 value) -> String
{
	if (value.fract() == 0.0 and value.abs() < 1e15)
	{
		return format("{:.0}", value);
	}
	else
	{
		return format("{}", value);
	}
}