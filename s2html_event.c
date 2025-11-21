#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include "s2html_event.h"

#define SIZE_OF_SYMBOLS (sizeof(symbols))
#define SIZE_OF_OPERATORS (sizeof(operators))
#define WORD_BUFF_SIZE 100

/********** Internal states and event of parser **********/
typedef enum
{
	PSTATE_IDLE,
	PSTATE_PREPROCESSOR_DIRECTIVE,
	PSTATE_SUB_PREPROCESSOR_MAIN,
	PSTATE_SUB_PREPROCESSOR_RESERVE_KEYWORD,
	PSTATE_SUB_PREPROCESSOR_ASCII_CHAR,
	PSTATE_HEADER_FILE,
	PSTATE_RESERVE_KEYWORD,
	PSTATE_NUMERIC_CONSTANT,
	PSTATE_STRING,
	PSTATE_SINGLE_LINE_COMMENT,
	PSTATE_MULTI_LINE_COMMENT,
	PSTATE_ASCII_CHAR
} pstate_e;

/********** global variables **********/

/* parser state variable */
static pstate_e state = PSTATE_IDLE;

/* sub state is used only in preprocessor state */
static pstate_e state_sub = PSTATE_SUB_PREPROCESSOR_MAIN;

/* event variable to store event and related properties */
static pevent_t pevent_data;
static int event_data_idx = 0;

static char word[WORD_BUFF_SIZE];
static int word_idx = 0;

static char *res_kwords_data[] = {"const", "volatile", "extern", "auto", "register",
								  "static", "signed", "unsigned", "short", "long",
								  "double", "char", "int", "float", "struct",
								  "union", "enum", "void", "typedef", ""};

static char *res_kwords_non_data[] = {"goto", "return", "continue", "break",
									  "if", "else", "for", "while", "do",
									  "switch", "case", "default", "sizeof", ""};

static char operators[] = {'/', '+', '*', '-', '%', '=', '<', '>', '~', '&', ',', '!', '^', '|'};
static char symbols[] = {'(', ')', '{', '[', ':'};

/********** state handlers **********/
pevent_t *pstate_idle_handler(FILE *fd, int ch);
pevent_t *pstate_single_line_comment_handler(FILE *fd, int ch);
pevent_t *pstate_multi_line_comment_handler(FILE *fd, int ch);
pevent_t *pstate_numeric_constant_handler(FILE *fd, int ch);
pevent_t *pstate_string_handler(FILE *fd, int ch);
pevent_t *pstate_header_file_handler(FILE *fd, int ch);
pevent_t *pstate_ascii_char_handler(FILE *fd, int ch);
pevent_t *pstate_reserve_keyword_handler(FILE *fd, int ch);
pevent_t *pstate_preprocessor_directive_handler(FILE *fd, int ch);
pevent_t *pstate_sub_preprocessor_main_handler(FILE *fd, int ch);

/********** Utility functions **********/

/* function to check if given word is reserved key word */
static int is_reserved_keyword(char *word)
{
	int idx = 0;

	/* search for data type reserved keyword */
	while (*res_kwords_data[idx])
	{
		if (strcmp(res_kwords_data[idx++], word) == 0)
			return RES_KEYWORD_DATA;
	}

	idx = 0; // reset index
	/* search for non data type reserved key word */
	while (*res_kwords_non_data[idx])
	{
		if (strcmp(res_kwords_non_data[idx++], word) == 0)
			return RES_KEYWORD_NON_DATA;
	}

	return 0; // word did not match, return false
}

/* function to check symbols */
static int is_symbol(char c)
{
	int idx;
	for (idx = 0; idx < SIZE_OF_SYMBOLS; idx++)
	{
		if (symbols[idx] == c)
			return 1;
	}

	return 0;
}

/* function to check operator */
static int is_operator(char c)
{
	int idx;
	for (idx = 0; idx < SIZE_OF_OPERATORS; idx++)
	{
		if (operators[idx] == c)
			return 1;
	}

	return 0;
}

/* to set parser event */
static void set_parser_event(pstate_e s, pevent_e e)
{
	pevent_data.data[event_data_idx] = '\0';
	pevent_data.length = event_data_idx;
	event_data_idx = 0;
	state = s;
	pevent_data.type = e;
}

/************ Event functions **********/

/* This function parses the source file and generate
 * event based on parsed characters and string
 */
pevent_t *get_parser_event(FILE *fd)
{
	int ch, pre_ch;
	pevent_t *evptr = NULL;
	/* Read char by char */
	while ((ch = fgetc(fd)) != EOF)
	{
#ifdef DEBUG
		//	putchar(ch);
#endif
		switch (state)
		{
		case PSTATE_IDLE:
			if ((evptr = pstate_idle_handler(fd, ch)) != NULL)
				return evptr;
			break;
		case PSTATE_SINGLE_LINE_COMMENT:
			if ((evptr = pstate_single_line_comment_handler(fd, ch)) != NULL)
				return evptr;
			break;
		case PSTATE_MULTI_LINE_COMMENT:
			if ((evptr = pstate_multi_line_comment_handler(fd, ch)) != NULL)
				return evptr;
			break;
		case PSTATE_PREPROCESSOR_DIRECTIVE:
			if ((evptr = pstate_preprocessor_directive_handler(fd, ch)) != NULL)
				return evptr;
			break;
		case PSTATE_RESERVE_KEYWORD:
			if ((evptr = pstate_reserve_keyword_handler(fd, ch)) != NULL)
				return evptr;
			break;
		case PSTATE_NUMERIC_CONSTANT:
			if ((evptr = pstate_numeric_constant_handler(fd, ch)) != NULL)
				return evptr;
			break;
		case PSTATE_STRING:
			if ((evptr = pstate_string_handler(fd, ch)) != NULL)
				return evptr;
			break;
		case PSTATE_HEADER_FILE:
			if ((evptr = pstate_header_file_handler(fd, ch)) != NULL)
				return evptr;
			break;
		case PSTATE_ASCII_CHAR:
			if ((evptr = pstate_ascii_char_handler(fd, ch)) != NULL)
				return evptr;
			break;
		default:
			printf("unknown state\n");
			state = PSTATE_IDLE;
			break;
		}
	}

	/* end of file is reached, move back to idle state and set EOF event */
	set_parser_event(PSTATE_IDLE, PEVENT_EOF);

	return &pevent_data; // return final event
}

/********** IDLE state Handler **********
 * Idle state handler identifies
 ****************************************/

pevent_t *pstate_idle_handler(FILE *fd, int ch)
{
	int pre_ch;
	switch (ch)
	{
	case '\'': // begining of ASCII char
		pevent_data.data[event_data_idx++] = ch;
		state = PSTATE_ASCII_CHAR;
		break;

	case '/':
		pre_ch = ch;
		if ((ch = fgetc(fd)) == '*') // multi line comment
		{
			if (event_data_idx) // we have regular exp in buffer first process that
			{
				fseek(fd, -2L, SEEK_CUR); // unget chars
				set_parser_event(PSTATE_IDLE, PEVENT_REGULAR_EXP);
				return &pevent_data;
			}
			else //	multi line comment begin
			{

				state = PSTATE_MULTI_LINE_COMMENT;
				pevent_data.data[event_data_idx++] = pre_ch;
				pevent_data.data[event_data_idx++] = ch;
			}
		}
		else if (ch == '/') // single line comment
		{
			if (event_data_idx) // we have regular exp in buffer first process that
			{
				fseek(fd, -2L, SEEK_CUR); // unget chars
				set_parser_event(PSTATE_IDLE, PEVENT_REGULAR_EXP);
				return &pevent_data;
			}
			else //	single line comment begin
			{

				state = PSTATE_SINGLE_LINE_COMMENT;
				pevent_data.data[event_data_idx++] = pre_ch;
				pevent_data.data[event_data_idx++] = ch;
			}
		}
		else // it is regular exp
		{
			pevent_data.data[event_data_idx++] = pre_ch;
			pevent_data.data[event_data_idx++] = ch;
		}
		break;
	case '#':
		pevent_data.data[event_data_idx++] = ch;
		state = PSTATE_PREPROCESSOR_DIRECTIVE;
		break;
	case '\"':
		pevent_data.data[event_data_idx++] = ch;
		state = PSTATE_STRING;
		break;

	case '0' ... '9':
		pevent_data.data[event_data_idx++] = ch;
		state = PSTATE_NUMERIC_CONSTANT; // detect numeric constant
		break;

	case 'a' ... 'z':
	case 'A' ... 'Z':
		pevent_data.data[event_data_idx++] = ch;
		word[word_idx++] = ch;
		state = PSTATE_RESERVE_KEYWORD;
		break;
	default:
		if (isspace(ch))
		{
			// whitespace → just return as regular exp
			pevent_data.data[event_data_idx++] = ch;
			set_parser_event(PSTATE_IDLE, PEVENT_REGULAR_EXP);
			return &pevent_data;
		}
		else if (is_symbol(ch) || is_operator(ch) || ch == ';' || ch == ',')
		{
			// treat ; , [ ] { } (and operators if you like) as their own tokens
			pevent_data.data[event_data_idx++] = ch;
			pevent_data.data[event_data_idx] = '\0';
			pevent_data.length = event_data_idx;
			event_data_idx = 0;
			pevent_data.type = PEVENT_REGULAR_EXP;
			return &pevent_data;
		}
		else
		{
			// normal char → just keep buffering
			pevent_data.data[event_data_idx++] = ch;
		}
		break;
	}

	return NULL;
}
pevent_t *pstate_preprocessor_directive_handler(FILE *fd, int ch)
{
	switch (state_sub)
	{
	case PSTATE_SUB_PREPROCESSOR_MAIN:
		return pstate_sub_preprocessor_main_handler(fd, ch);

	case PSTATE_SUB_PREPROCESSOR_RESERVE_KEYWORD:
		return pstate_reserve_keyword_handler(fd, ch);

	case PSTATE_SUB_PREPROCESSOR_ASCII_CHAR:
		return pstate_ascii_char_handler(fd, ch);

	default:
		printf("unknown preprocessor state\n");
		state = PSTATE_IDLE;
		break;
	}

	return NULL;
}

pevent_t *pstate_sub_preprocessor_main_handler(FILE *fd, int ch)
{
	if (ch == '<' || ch == '\"')
	{
		// Finalize "#include " as PREPROCESSOR_DIRECTIVE
		pevent_data.data[event_data_idx] = '\0';
		pevent_data.length = event_data_idx;
		pevent_data.type = PEVENT_PREPROCESSOR_DIRECTIVE;
		pevent_data.property = 0;

		// Switch to header file state
		state = PSTATE_HEADER_FILE;
		event_data_idx = 0;

		// Give back '<' or '"' so header_file_handler sees it
		fseek(fd, -1L, SEEK_CUR);

		return &pevent_data;
	}
	else if (ch == '\n' || ch == EOF)
	{
		// Normal directive without header
		pevent_data.data[event_data_idx] = '\0';
		pevent_data.length = event_data_idx;
		pevent_data.type = PEVENT_PREPROCESSOR_DIRECTIVE;
		pevent_data.property = 0;

		state = PSTATE_IDLE;
		event_data_idx = 0;

		if (ch != EOF)
			fseek(fd, -1L, SEEK_CUR);

		return &pevent_data;
	}
	else
	{
		// Keep collecting until we hit '<' or '"'
		pevent_data.data[event_data_idx++] = ch;
		return NULL;
	}
}

pevent_t *pstate_header_file_handler(FILE *fd, int ch)
{
	static int end_delim = 0;

	if (event_data_idx == 0)
	{ // first char is the opener
		if (ch == '<')
		{
			pevent_data.property = STD_HEADER_FILE;
			end_delim = '>';
		}
		else if (ch == '\"')
		{
			pevent_data.property = USER_HEADER_FILE;
			end_delim = '\"';
		}
		else
		{
			pevent_data.data[event_data_idx++] = ch;
			return NULL;
		} // fallback
		return NULL; // don't store the opening delimiter
	}

	if (ch == end_delim)
	{ // reached the closer; don't store it
		pevent_data.data[event_data_idx] = '\0';
		set_parser_event(PSTATE_IDLE, PEVENT_HEADER_FILE);
		end_delim = 0;
		return &pevent_data;
	}

	pevent_data.data[event_data_idx++] = ch;
	return NULL;
}

pevent_t *pstate_reserve_keyword_handler(FILE *fd, int ch)
{
	if (isalnum(ch) || ch == '_') // still part of word
	{
		pevent_data.data[event_data_idx++] = ch;
		word[word_idx++] = ch;
		return NULL;
	}
	else
	{
		word[word_idx] = '\0'; // terminate word
		int kw_type = is_reserved_keyword(word);

		if (kw_type)
		{
			pevent_data.property = kw_type; // DATA / NONDATA
			set_parser_event(PSTATE_IDLE, PEVENT_RESERVE_KEYWORD);
		}
		else
		{
			set_parser_event(PSTATE_IDLE, PEVENT_REGULAR_EXP);
		}

		word_idx = 0;

		fseek(fd, -1L, SEEK_CUR); // give back delimiter
		return &pevent_data;
	}
}

pevent_t *pstate_numeric_constant_handler(FILE *fd, int ch)
{
	if (isdigit(ch) || ch == '.') // still part of number
	{
		pevent_data.data[event_data_idx++] = ch;
		return NULL;
	}
	else
	{
		// Do NOT store this non-digit char in the buffer
		pevent_data.data[event_data_idx] = '\0';

		pevent_data.type = PEVENT_NUMERIC_CONSTANT;
		pevent_data.property = 0;
		pevent_data.length = event_data_idx;

		// Reset for next token
		event_data_idx = 0;
		state = PSTATE_IDLE;

		// Give back delimiter so it is re-parsed by idle handler
		fseek(fd, -1L, SEEK_CUR);

		return &pevent_data;
	}
}

pevent_t *pstate_string_handler(FILE *fd, int ch)
{
	static int prev_ch = 0; // remember previous char

	pevent_data.data[event_data_idx++] = ch;

	// If we see a closing quote that is NOT escaped
	if (ch == '"' && prev_ch != '\\')
	{
		pevent_data.data[event_data_idx] = '\0'; // null terminate
		set_parser_event(PSTATE_IDLE, PEVENT_STRING);
		prev_ch = 0; // reset
		return &pevent_data;
	}

	prev_ch = ch; // update previous character
	return NULL;  // not done yet
}

pevent_t *pstate_single_line_comment_handler(FILE *fd, int ch)
{
	int pre_ch;
	switch (ch)
	{
	case '\n': /* single line comment ends here */
		pre_ch = ch;
		pevent_data.data[event_data_idx++] = ch;
		set_parser_event(PSTATE_IDLE, PEVENT_SINGLE_LINE_COMMENT);
		return &pevent_data;
	default: // collect single line comment chars
		pevent_data.data[event_data_idx++] = ch;
		break;
	}

	return NULL;
}
pevent_t *pstate_multi_line_comment_handler(FILE *fd, int ch)
{
	int pre_ch;
	switch (ch)
	{
	case '*': /* comment might end here */
		pre_ch = ch;
		pevent_data.data[event_data_idx++] = ch;
		if ((ch = fgetc(fd)) == '/')
		{
			pre_ch = ch;
			pevent_data.data[event_data_idx++] = ch;
			set_parser_event(PSTATE_IDLE, PEVENT_MULTI_LINE_COMMENT);
			return &pevent_data;
		}
		else // multi line comment string still continued
		{
			fseek(fd, -1L, SEEK_CUR);
		}
		break;
	case '/':
		/* go back by two steps and read previous char */
		fseek(fd, -2L, SEEK_CUR); // move two steps back
		pre_ch = fgetc(fd);		  // read a char
		fgetc(fd);				  // to come back to current offset

		pevent_data.data[event_data_idx++] = ch;
		if (pre_ch == '*')
		{
			set_parser_event(PSTATE_IDLE, PEVENT_MULTI_LINE_COMMENT);
			return &pevent_data;
		}
		break;
	default: // collect multi-line comment chars
		pevent_data.data[event_data_idx++] = ch;
		break;
	}

	return NULL;
}
pevent_t *pstate_ascii_char_handler(FILE *fd, int ch)
{
	static int in_escape = 0;

	pevent_data.data[event_data_idx++] = ch;

	if (event_data_idx == 1 && ch != '\'')
	{
		set_parser_event(PSTATE_IDLE, PEVENT_REGULAR_EXP);
		return &pevent_data;
	}

	if (in_escape)
	{
		// whatever follows backslash belongs to the escape
		in_escape = 0;
		return NULL;
	}

	if (ch == '\\')
	{
		in_escape = 1; // mark escape mode
		return NULL;
	}

	if (ch == '\'' && event_data_idx > 1)
	{
		// found closing quote
		pevent_data.data[event_data_idx] = '\0';
		set_parser_event(PSTATE_IDLE, PEVENT_ASCII_CHAR);
		in_escape = 0;
		return &pevent_data;
	}

	return NULL;
}