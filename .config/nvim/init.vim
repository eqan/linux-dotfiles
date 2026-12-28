" Keep Vimagit's direct-open mapping separate from the toggle in larbs.lua.
let g:magit_show_magit_mapping = '<M-M>'

if ! filereadable(system('echo -n "${XDG_CONFIG_HOME:-$HOME/.config}/nvim/autoload/plug.vim"'))
	echo "Downloading junegunn/vim-plug to manage plugins..."
	silent !mkdir -p ${XDG_CONFIG_HOME:-$HOME/.config}/nvim/autoload/
	silent !curl "https://raw.githubusercontent.com/junegunn/vim-plug/master/plug.vim" > ${XDG_CONFIG_HOME:-$HOME/.config}/nvim/autoload/plug.vim
	augroup larbs_plug_bootstrap
		autocmd!
	autocmd VimEnter * PlugInstall --sync
	augroup END
endif

map <M-,> :keepp /<++><CR>ca<
imap <M-,> <esc>:keepp /<++><CR>ca<

call plug#begin(system('echo -n "${XDG_CONFIG_HOME:-$HOME/.config}/nvim/plugged"'))
Plug 'tpope/vim-surround'
Plug 'junegunn/goyo.vim'
Plug 'jreybert/vimagit'
Plug 'vimwiki/vimwiki'
Plug 'tpope/vim-commentary'
Plug 'ap/vim-css-color'
Plug 'lervag/vimtex'
call plug#end()

" Use the existing Tectonic compiler and Zathura PDF viewer for LaTeX.
let g:vimtex_compiler_method = 'tectonic'
let g:vimtex_view_method = 'zathura'
let g:vimtex_view_automatic = 1

set notermguicolors
set title
set bg=light
set mouse=a
set nohlsearch
set clipboard+=unnamedplus
set noshowmode
set noruler
set laststatus=0
set noshowcmd
colorscheme vim

" Some basics:
	nnoremap c "_c
	filetype plugin on
	syntax on
	set encoding=utf-8
	set number relativenumber
	set arabicshape

" Toggle Neovim's built-in right-to-left shaping for Urdu/Arabic buffers.
function! s:toggle_urdu_display() abort
	let b:urdu_display_manual = 1
	if &l:arabic
		setlocal noarabic
	else
		setlocal arabic
		setlocal keymap=
	endif
endfunction
nnoremap <M-u> :call <SID>toggle_urdu_display()<CR>
inoremap <M-u> <C-o>:call <SID>toggle_urdu_display()<CR>

function! s:auto_urdu_display() abort
	if &l:filetype !=# 'mail' || get(b:, 'urdu_display_manual', 0) || &l:arabic
		return
	endif
	if search('[؀-ۿ]', 'nw') > 0
		setlocal arabic
		setlocal keymap=
	endif
endfunction

function! s:ensure_mail_body_editable() abort
	if &l:filetype ==# 'mail'
		setlocal modifiable noreadonly
	endif
endfunction

function! s:keep_mail_body_editable() abort
	if &l:filetype ==# 'mail' && !&l:modifiable
		setlocal modifiable
	endif
endfunction

lua << EOF
if not vim.g.larbs_mail_paste_guard then
	local original_paste = vim.paste
	vim.paste = function(lines, phase)
		local buf = vim.api.nvim_get_current_buf()
		if vim.bo[buf].filetype == 'mail' then
			vim.bo[buf].modifiable = true
			vim.bo[buf].readonly = false
		end
		return original_paste(lines, phase)
	end
	vim.g.larbs_mail_paste_guard = true
end
EOF

augroup larbs_mail_urdu
	autocmd!
	autocmd FileType mail call <SID>ensure_mail_body_editable() | call <SID>auto_urdu_display()
	autocmd BufEnter * call <SID>ensure_mail_body_editable()
	autocmd OptionSet modifiable call <SID>keep_mail_body_editable()
	autocmd TextChanged,TextChangedI * call <SID>auto_urdu_display()
augroup END
" Enable autocompletion:
	set wildmode=longest,list,full

augroup larbs_nvim_config_events
	autocmd!
" Disables automatic commenting on newline:
	autocmd FileType * setlocal formatoptions-=c formatoptions-=r formatoptions-=o
" Perform dot commands over visual blocks:
	vnoremap . :normal .<CR>
" Goyo plugin makes text more readable when writing prose:
	map <M-f> :Goyo \| set bg=light \| set linebreak<CR>
" Alt+o toggles spell-checking; 'o' for 'orthography':
	map <M-o> :setlocal spell! spelllang=en_us<CR>
" Splits open at the bottom and right, which is non-retarded, unlike vim defaults.
	set splitbelow splitright

" Shortcutting split navigation, saving a keypress:
	map <C-h> <C-w>h
	map <C-j> <C-w>j
	map <C-k> <C-w>k
	map <C-l> <C-w>l

" Replace ex mode with gq
	map Q gq

" Check file in shellcheck:
	map <M-s> :!clear && shellcheck -x %<CR>

	" Open my bibliography file in split (Alt+b is the LF sidebar).
	nnoremap <M-B> :vsp<space>$BIB<CR>
	map <M-r> :vsp<space>$REFER<CR>

" Replace all is aliased to S.
	nnoremap S :%s//g<Left><Left>

" Compile document, be it groff/LaTeX/markdown/etc.
	map <M-c> :w! \| !compiler "%:p"<CR>

" Alt+p dispatches to the preview for the current filetype in larbs.lua.

" Ensure files are read as what I want:
	let g:vimwiki_ext2syntax = {'.Rmd': 'markdown', '.rmd': 'markdown','.md': 'markdown', '.markdown': 'markdown', '.mdown': 'markdown'}
	map <M-v> :VimwikiIndex<CR>
	let g:vimwiki_list = [{'path': '~/.local/share/nvim/vimwiki', 'syntax': 'markdown', 'ext': '.md'}]
	autocmd BufRead,BufNewFile /tmp/calcurse*,~/.calcurse/notes/* set filetype=markdown
	autocmd BufRead,BufNewFile *.ms,*.me,*.mom,*.man set filetype=groff
	autocmd BufRead,BufNewFile *.tex set filetype=tex

" Save file as sudo on files that require root permission
	cabbrev w!! execute 'silent! write !sudo tee % >/dev/null' <bar> edit!

" Keep NeoMutt's external editor on one editable buffer; Goyo adds
" nonmodifiable margin buffers that can steal terminal paste focus.
	autocmd BufRead,BufNewFile /tmp/neomutt* nnoremap <buffer> ZZ :x!<CR>
	autocmd BufRead,BufNewFile /tmp/neomutt* nnoremap <buffer> ZQ :q!<CR>

" Automatically deletes all trailing whitespace and newlines at end of file on save. & reset cursor position
	autocmd BufWritePre * let currPos = getpos(".")
	autocmd BufWritePre * %s/\s\+$//e
	autocmd BufWritePre * %s/\n\+\%$//e
  autocmd BufWritePre *.[ch] %s/\%$/\r/e " add trailing newline for ANSI C standard
  autocmd BufWritePre *neomutt* %s/^--$/-- /e " dash-dash-space signature delimiter in emails
	autocmd BufWritePre * cal cursor(currPos[1], currPos[2])

" When shortcut files are updated, renew bash and ranger configs with new material:
	autocmd BufWritePost bm-files,bm-dirs !shortcuts
" Run xrdb whenever Xdefaults or Xresources are updated.
	autocmd BufRead,BufNewFile Xresources,Xdefaults,xresources,xdefaults set filetype=xdefaults
	autocmd BufWritePost Xresources,Xdefaults,xresources,xdefaults !xrdb %
" Recompile dwmblocks on config edit.
	autocmd BufWritePost ~/.local/src/dwmblocks/config.h !cd ~/.local/src/dwmblocks/; sudo make install && { killall -q dwmblocks;setsid -f dwmblocks }
	augroup END

" Turns off highlighting on the bits of code that are changed, so the line that is changed is highlighted but the actual text that has changed stands out on the line and is readable.
if &diff
    highlight! link DiffText MatchParen
endif

" Function for toggling the bottom statusbar:
let s:hidden_all = 0
function! ToggleHiddenAll()
    if s:hidden_all  == 0
        let s:hidden_all = 1
        set noshowmode
        set noruler
        set laststatus=0
        set noshowcmd
    else
        let s:hidden_all = 0
        set showmode
        set ruler
        set laststatus=2
        set showcmd
    endif
endfunction
nnoremap <M-h> :call ToggleHiddenAll()<CR>

function! ReloadNeovimConfig() abort
	let l:config = stdpath('config') . '/init.vim'
	if empty(l:config) || !filereadable(l:config)
		echoerr "Neovim config file not found"
		return
	endif
	" Reload this stateless config module while retaining live terminal jobs.
	lua package.loaded["larbs.lsp"] = nil
	execute "source " . fnameescape(l:config)
	echo "Neovim config reloaded"
endfunction
command! ConfigReload call ReloadNeovimConfig()
nnoremap <silent> <M-S-r> :ConfigReload<CR>

" Native terminal panel, lf sidebar, Git review, and built-in LSP setup.
lua require('larbs').setup()

" Load command shortcuts generated from bm-dirs and bm-files via shortcuts script.
" Here leader is ";".
" So ":vs ;cfz" will expand into ":vs /home/<user>/.config/zsh/.zshrc"
" if typed fast without the timeout.
silent! source ${XDG_CONFIG_HOME:-$HOME/.config}/nvim/shortcuts.vim
