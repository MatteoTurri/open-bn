/*
 * The XML parser of the EDSystem library: tags without attributes, entities and the XML declaration.
 */

#include <ctype.h>
#include <stdlib.h>
#include <string.h>

#include "edres.h"
#include "edxml.h"

typedef struct {
	/* 0x00 */ char *name; /* without "&" and ";" */
	/* 0x04 */ char *text;
} XMLEntity; /* size = 0x08 */

/* The attributes of the XML declaration, in the order of xml_attributes. */
typedef struct {
	/* 0x00 */ char *version;
	/* 0x04 */ char *encoding;
} XMLDeclaration; /* size = 0x08 */

/* What parse_declaration expects next. */
enum {
	DECL_START, /* "<?" */
	DECL_NAME, /* "xml" */
	DECL_ATTRIBUTES /* the attributes and "?>" */
};

static XMLEntity entities[] = {
	{ _res_StrID_XmlTagAmp, "&" },
	{ _res_StrID_XmlTagLt, "<" },
	{ _res_StrID_XmlTagGt, ">" },
	{ _res_StrID_XmlTagApos, "'" },
	{ _res_StrID_XmlTagQuot, "\"" },
	{ 0, 0 },
};

static char *xml_attributes[] = {
	_res_StrID_XmlTagVersion,
	_res_StrID_XmlTagEncoding,
	0,
};

static char *skip_space(char *p)
{
	while (isspace(*p)) {
		p++;
	}
	return p;
}

/* Returns what follows the tag at p, or 0 if its name does not start with that of tag, which ends with ">". */
static char *match_tag(char *p, char *tag)
{
	if (tag == 0) {
		return 0;
	}
	while (*p == *tag && *p != '>') {
		p++;
		tag++;
	}
	return *tag == '>' ? p + 1 : 0; /* NOTE: bug: the ">" at p is not checked: "</B </A>" is accepted */
}

/* Moves *tag to the entry of the tag at name, or to the end of the table. Returns what follows the ">", or 0. */
static char *find_tag(char *name, const XMLTag **tag)
{
	char *p;

	p = strchr(name, '>');
	if (p != 0) {
		char *end = p + 1;

		while ((*tag)->name != 0) {
			if (strncmp(name, (*tag)->name, p - name) == 0 && (*tag)->name[p - name] == '\0') {
				break;
			}
			(*tag)++;
		}
		p = end;
	}
	return p;
}

/* The text of an entity; 0 if it is unknown. */
static char *find_entity(char *name, int len)
{
	XMLEntity *entity;

	for (entity = entities; entity->name != 0; entity++) {
		if (strncmp(name, entity->name, len) == 0) { /* NOTE: bug: the start of a name is enough: "&l;" */
			break;
		}
	}
	return entity->text;
}

static int parse_hex(char *p)
{
	int value = 0;

	while (isxdigit(*p)) {
		value = value * 16 + (isdigit(*p) ? *p - '0' : (*p | 0x20) - 'a' + 10);
		p++;
	}
	return value;
}

/* Decodes in place the entities of the text up to end. Returns the position of end, or 0 on an error. */
static char *decode_text(char *p, int end)
{
	char *out = p;

	while (*p != end) {
		if (*p == '\0') {
			return 0;
		}
		if (*p == '&') {
			char *semicolon = strchr(p + 1, ';');

			if (semicolon == 0) {
				return 0;
			}
			if (p[1] == '#') {
				int code;

				if (p[2] == 'x') {
					code = parse_hex(p + 3);
				} else {
					code = atoi(p + 2);
				}
				if (code & 0xFF00) { /* a two-byte character */
					*out++ = code >> 8;
					code &= 0xFF;
				}
				*out++ = code;
			} else {
				char *text = find_entity(p + 1, semicolon - p - 1);

				if (text == 0) {
					return 0;
				}
				*out++ = *text;
			}
			p = semicolon + 1;
		} else {
			*out++ = *p++;
		}
	}
	if (out != p) {
		*out = '\0';
	}
	return p;
}

/*
 * Parses the contents of the tag at parent (0: the whole document), up to its closing tag. Returns what follows it,
 * or 0 on an error. The handlers are called only for the known tags inside known tags.
 */
static char *parse_contents(char *p, char *parent, XMLContext *ctx, int known)
{
	int has_tags = 0;
	const XMLTag *tag;
	char *name;

	while (p = skip_space(p), *p != '\0') {
		if (*p == '<') {
			tag = ctx->tags;
			p++;
			if (*p != '/') {
				name = p;
				p = find_tag(name, &tag);
				if (p == 0) {
					break;
				}
				has_tags = 1;
				if (tag->name != 0) {
					if (known && tag->enter != 0) {
						tag->enter(p, ctx);
					}
					p = parse_contents(p, name, ctx, known);
				} else {
					p = parse_contents(p, name, ctx, 0);
				}
				if (p == 0) {
					break;
				}
			} else {
				name = match_tag(p + 1, parent);
				if (name != 0) {
					find_tag(parent, &tag);
					if (known && tag->leave != 0) {
						tag->leave(p - 1, ctx);
					}
				}
				return name;
			}
		} else {
			if (has_tags || parent == 0) {
				return 0;
			}
			p = decode_text(p, '<');
			if (p == 0) {
				return 0;
			}
		}
	}
	return parent == 0 ? p : 0;
}

/* Returns what follows the prefix at p, or 0 if it is not there. */
static char *skip_prefix(char *p, char *prefix)
{
	while (*p == *prefix && *p != '\0') {
		p++;
		prefix++;
	}
	return *prefix == '\0' ? p : 0;
}

/*
 * Reads the attribute name="value" at p and returns what follows it, or 0 on an error. With another attribute there,
 * *value is 0 and p is returned.
 */
static char *parse_attribute(char *p, char *name, char **value)
{
	char *end;

	*value = 0;
	end = skip_prefix(p, name);
	if (end != 0) {
		char *q = skip_space(end);

		if (*q == '=') {
			q = skip_space(q + 1);
			if (*q == '"') {
				q++;
				*value = q;
				end = decode_text(q, '"');
				if (end != 0) {
					*end = '\0';
					return end + 1;
				}
			}
		}
		return 0;
	}
	return p;
}

/* Parses the XML declaration at the start of the document. Returns what follows it, or 0 on an error. */
static char *parse_declaration(char *p, char **values)
{
	int state = DECL_START;

	while (p = skip_space(p), *p != '\0') {
		switch (state) {
		case DECL_START:
			p = skip_prefix(p, _res_StrID_XmlTagStart);
			if (p == 0) {
				return 0;
			}
			state = DECL_NAME;
			break;
		case DECL_NAME:
			p = skip_prefix(p, _res_StrID_XmlTag);
			if (p == 0) {
				return 0;
			}
			state = DECL_ATTRIBUTES;
			break;
		case DECL_ATTRIBUTES: {
			char **name;
			char **value;
			char *text;

			for (name = xml_attributes, value = values;; name++, value++) {
				if (*name == 0) {
					return skip_prefix(p, _res_StrID_XmlTagEnd);
				}
				p = parse_attribute(p, *name, &text);
				if (p == 0) {
					return 0;
				}
				if (text != 0) {
					*value = text;
					break;
				}
			}
			break;
		}
		}
	}
	return 0;
}

/*
 * Parses text, which is modified and must stay in memory: the strings of the answer point into it. work receives
 * the context and the answer. Returns the answer, or 0 if the text is not the XML expected.
 */
void *ParseXMLContents(char *text, void *work, const XMLTag *tags)
{
	XMLContext *ctx = work;
	XMLDeclaration decl;

	memset(ctx, 0, sizeof(*ctx));
	memset(&decl, 0, sizeof(decl));
	ctx->tags = tags;
	text = parse_declaration(text, (char **)&decl);
	if (text != 0) {
		if (decl.version == 0 || strcmp(decl.version, _res_StrID_XmlVersion) != 0) {
			return 0;
		}
		if (decl.encoding == 0 || strcmp(decl.encoding, _res_StrID_XmlEncoding) != 0) {
			return 0;
		}
		if (parse_contents(text, 0, ctx, 1) == 0) {
			return 0;
		}
		return XML_ANSWER(ctx);
	}
	return 0;
}
