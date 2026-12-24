//Modify this file to change what commands output to your statusbar, and recompile using the make command.
static const Block blocks[] = {
	/* Icon */	/* Command */		/* Interval */	/* Signal */
	{"", "sb-volume",     10, 10},
	{"", "sb-brightness",  0, 23},
	{"", "sb-internet",   20,  4},
	{"", "sb-bluetooth",  20, 21},
	{"", "sb-nightlight", 30, 24},
	{"", "sb-camera",     30, 22},
	{"", "sb-recording",   1, 26},
	{"", "sb-cpu",        30, 18},
	{"", "sb-memory",     30, 14},
	{"", "sb-battery",    30,  3},
	{"", "sb-power",      30, 27},
	{"", "sb-weather",   600, 25},
	{"", "sb-clock",      30,  1},
};

// Separate status groups without crowding the icons and values.
static char *delim = " · ";

// Have dwmblocks automatically recompile and run when you edit this file in
// vim with the following line in your vimrc/init.vim:

// autocmd BufWritePost ~/.local/src/dwmblocks/config.h !cd ~/.local/src/dwmblocks/; sudo make install && { killall -q dwmblocks;setsid dwmblocks & }
