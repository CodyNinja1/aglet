use std::io::{self, Write};

fn main() {
    loop {
        print!("> ");
        io::stdout().flush().expect("Failed to flush stdout");

        let mut input = String::new();
        if io::stdin().read_line(&mut input).is_err() {
            println!("Error reading input. Please try again.");
            continue;
        }

        let trimmed = input.trim();
        if trimmed.eq_ignore_ascii_case("quit") || trimmed.eq_ignore_ascii_case("exit") {
            println!("Goodbye!");
            break;
        }

        if trimmed.is_empty() {
            continue;
        }

        match evaluate(trimmed) {
            Ok(result) => println!("= {}\n", format_number(result)),
            Err(err) => println!("Error: {}\n", err),
        }
    }
}

fn evaluate(expr: &str) -> Result<f64, String> {
    let parts: Vec<&str> = expr.split_whitespace().collect();
    if parts.len() != 3 {
        return Err("Use the format: <number> <+|-|*|/> <number> (e.g., 8 * 4)".to_string());
    }

    let left: f64 = parts[0]
        .parse()
        .map_err(|_| format!("Invalid number: '{}'", parts[0]))?;
    let op = parts[1];
    let right: f64 = parts[2]
        .parse()
        .map_err(|_| format!("Invalid number: '{}'", parts[2]))?;

    if !left.is_finite() || !right.is_finite() {
        return Err("Numbers must be finite.".to_string());
    }

    match op {
        "+" => Ok(left + right),
        "-" => Ok(left - right),
        "*" => Ok(left * right),
        "/" => {
            if right == 0.0 {
                Err("Cannot divide by zero.".to_string())
            } else {
                Ok(left / right)
            }
        }
        _ => Err(format!("Unsupported operator: '{}'. Use +, -, *, or /.", op)),
    }
}

fn format_number(value: f64) -> String {
    if value.fract() == 0.0 && value.abs() < 1e15 {
        format!("{:.0}", value)
    } else {
        format!("{}", value)
    }
}