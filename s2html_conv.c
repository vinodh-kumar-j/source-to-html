#include <stdio.h>
#include <string.h>
#include "s2html_event.h"
#include "s2html_conv.h"

/* Helper: print a C-string to `fp`, escaping HTML special characters
 * and updating the line-number counter whenever a '\n' is printed.
 */
static void html_escape_and_print(FILE *fp, const char *data, int *lineno)
{
    for (int i = 0; data[i] != '\0'; ++i)
    {
        char c = data[i];
        if (c == '&')
            fputs("&amp;", fp);
        else if (c == '<')
            fputs("&lt;", fp);
        else if (c == '>')
            fputs("&gt;", fp);
        else if (c == '"')
            fputs("&quot;", fp);
        else
            fputc(c, fp);

        if (c == '\n')
            fprintf(fp, "<span class=\"lineno\">%-4d </span>", ++(*lineno));
    }
}

void html_begin(FILE *dest_fp, int type)
{
    fprintf(dest_fp, "<!DOCTYPE html>\n");
    fprintf(dest_fp, "<html lang=\"en-US\">\n");
    fprintf(dest_fp, "<head>\n");
    fprintf(dest_fp, "<title>%s</title>\n", "sode2html");
    fprintf(dest_fp, "<meta charset=\"UTF-8\">\n");
    fprintf(dest_fp, "<link rel=\"stylesheet\" href=\"styles.css\">\n");
    fprintf(dest_fp, "</head>\n");
    fprintf(dest_fp, "<body style=\"background-color:lightgrey;\">\n");
    fprintf(dest_fp, "<pre>\n");
    fprintf(dest_fp, "<span class=\"lineno\">%-4d </span>", 1);
}

void html_end(FILE *dest_fp, int type)
{
    fprintf(dest_fp, "</pre>\n");
    fprintf(dest_fp, "</body>\n");
    fprintf(dest_fp, "</html>\n");
}

void source_to_html(FILE *fp, pevent_t *event)
{
    static int lineno = 1;

    if (event == NULL)
        return;

    switch (event->type)
    {
    case PEVENT_PREPROCESSOR_DIRECTIVE:
        fprintf(fp, "<span class=\"preprocess_dir\">");
        html_escape_and_print(fp, event->data, &lineno);
        fprintf(fp, "</span>");
        break;

    case PEVENT_MULTI_LINE_COMMENT:
    case PEVENT_SINGLE_LINE_COMMENT:
        fprintf(fp, "<span class=\"comment\">");
        html_escape_and_print(fp, event->data, &lineno);
        fprintf(fp, "</span>");
        break;

    case PEVENT_STRING:
        fprintf(fp, "<span class=\"string\">");
        html_escape_and_print(fp, event->data, &lineno);
        fprintf(fp, "</span>");
        break;

    case PEVENT_HEADER_FILE:
        if (event->property == USER_HEADER_FILE)
        {
            fprintf(fp, "<span class=\"header_file\">");
            html_escape_and_print(fp, event->data, &lineno);
            fprintf(fp, "</span>");
        }
        else
        {
            fprintf(fp, "<span class=\"header_file\">&lt;");
            html_escape_and_print(fp, event->data, &lineno);
            fprintf(fp, "&gt;</span>");
        }
        break;

    case PEVENT_REGULAR_EXP:
        html_escape_and_print(fp, event->data, &lineno);
        break;

    case PEVENT_NUMERIC_CONSTANT:
        fprintf(fp, "<span class=\"numeric_constant\">");
        html_escape_and_print(fp, event->data, &lineno);
        fprintf(fp, "</span>");
        break;

    case PEVENT_RESERVE_KEYWORD:
        if (event->property == RES_KEYWORD_DATA)
            fprintf(fp, "<span class=\"reserved_key1\">");
        else
            fprintf(fp, "<span class=\"reserved_key2\">");
        html_escape_and_print(fp, event->data, &lineno);
        fprintf(fp, "</span>");
        break;

    case PEVENT_ASCII_CHAR:
        /* Always treat the full character literal as one token */
        fprintf(fp, "<span class=\"ascii_char\">");
        html_escape_and_print(fp, event->data, &lineno);
        fprintf(fp, "</span>");
        break;

    case PEVENT_EOF:
        /* Ensure last line number is printed even if file didn’t end with newline */
        fprintf(fp, "\n<span class=\"lineno\">%-4d </span>", ++lineno);
        break;

    default:
        fprintf(stderr, "Unknown event (type=%d)\n", event->type);
        break;
    }
}