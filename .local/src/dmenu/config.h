/* See LICENSE file for copyright and license details. */

static int topbar = 1;
static const char *fonts[] = { "Roboto Mono:size=11" };
static const char *prompt = NULL;
static const char *colors[SchemeLast][2] = {
	[SchemeNorm] = { "#ebdbb2", "#1d2021" },
	[SchemeSel] = { "#1d2021", "#83a598" },
	[SchemeOut] = { "#ebdbb2", "#3c3836" },
};
static unsigned int lines = 0;
static const char worddelimiters[] = " ";
