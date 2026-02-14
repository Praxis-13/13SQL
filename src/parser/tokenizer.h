/*
 * Tokenizer for MVP SQL: turns a single statement string into a sequence of tokens.
 * Keywords, identifiers, literals (integer/string), and symbols. No execution or schema access.
 */

#ifndef TOKENIZER_H
#define TOKENIZER_H

#include <stdexcept>
#include <string>
#include <vector>

typedef enum TokenType {
	TOKEN_KEYWORD,
	TOKEN_IDENTIFIER,
	TOKEN_LITERAL_INT,
	TOKEN_LITERAL_STRING,
	TOKEN_SYMBOL
} TokenType;

struct Token {
	TokenType   type;
	std::string value;
};

// Returns a short label for a TokenType (e.g. "KEYWORD", "IDENTIFIER").
inline const char* token_type_str(TokenType t) {
	switch (t) {
	case TOKEN_KEYWORD:
		return "KEYWORD";
	case TOKEN_IDENTIFIER:
		return "IDENTIFIER";
	case TOKEN_LITERAL_INT:
		return "LITERAL_INT";
	case TOKEN_LITERAL_STRING:
		return "LITERAL_STRING";
	case TOKEN_SYMBOL:
		return "SYMBOL";
	}
	return "UNKNOWN";
}

// Tokenizes one statement string (e.g. "CREATE TABLE t;").
// Returns token sequence; throws std::runtime_error on unrecognized or malformed input.
std::vector<Token> tokenize(const std::string& input);

#endif /* TOKENIZER_H */
