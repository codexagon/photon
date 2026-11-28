#ifndef TOKEN_H
#define TOKEN_H

#include "util/memory/arena.h"
#include "util/str/str.h"

typedef enum tokentype {
	TKN_BOLD,
	TKN_ITALIC,
	TKN_CODESPAN,
	TKN_HYPERLINK,
	TKN_IMAGE,
} TokenType;

typedef struct token {
	TokenType type;
	struct token *next;

	// for bold, italic, codespan, hyperlink text & image alt text
	Slice text;
	union {
		Slice linkUrl;
		Slice imgSrc;
	};
} Token;

Token *tokenMake(Arena *arena, TokenType type);

typedef struct tokenlist {
	Token *head;
	Token *tail;
} TokenList;

void tokenAdd(TokenList *list, Token *token);
void tokenPrint(Token *t);

#endif
