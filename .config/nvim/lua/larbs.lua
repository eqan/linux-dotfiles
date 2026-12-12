local M = {}

local api = vim.api
local terminals = {}
local panel_win
local panel_kind
local lf_state
local html_preview
local tex_preview_builds = {}
local markdown_preview_builds = {}
local quitting_after_last_main_window = false

local function project_root(bufnr)
	local root = vim.fs.root(bufnr, {
		{ "Cargo.toml", "rust-project.json", "package.json", "pyproject.toml", "go.mod" },
		".git",
	})
	return root or vim.fn.getcwd()
end

local function valid_window(win)
	return win and api.nvim_win_is_valid(win)
end

local function current_root()
	if valid_window(panel_win) and panel_kind and terminals[panel_kind] then
		return terminals[panel_kind].root or vim.fn.getcwd()
	end
	return project_root(api.nvim_get_current_buf())
end

local function job_running(job)
	return job and job > 0 and vim.fn.jobwait({ job }, 0)[1] == -1
end

local function open_panel()
	if valid_window(panel_win) then
		return panel_win
	end

	vim.cmd("botright 15new")
	panel_win = api.nvim_get_current_win()
	vim.wo[panel_win].winfixheight = true
	vim.wo[panel_win].number = false
	vim.wo[panel_win].relativenumber = false
	vim.wo[panel_win].signcolumn = "no"
	return panel_win
end

local function hide_panel()
	if valid_window(panel_win) then
		local tab = api.nvim_win_get_tabpage(panel_win)
		if #api.nvim_tabpage_list_wins(tab) > 1 then
			api.nvim_win_close(panel_win, true)
		else
			api.nvim_win_set_buf(panel_win, api.nvim_create_buf(true, false))
		end
	end
	panel_win, panel_kind = nil, nil
end

local function show_terminal(kind, command)
	local entry = terminals[kind]
	local current_buf = valid_window(panel_win) and api.nvim_win_get_buf(panel_win) or nil
	local root = current_root()
	if entry and job_running(entry.job) then
		root = entry.root or root
	end

	if valid_window(panel_win) and current_buf == (entry and entry.buf) and job_running(entry.job) then
		api.nvim_set_current_win(panel_win)
		vim.cmd("startinsert")
		return
	end

	local win = open_panel()
	panel_win, panel_kind = win, kind
	if entry and entry.buf and api.nvim_buf_is_valid(entry.buf) and job_running(entry.job) then
		api.nvim_win_set_buf(win, entry.buf)
	else
		local buf = api.nvim_create_buf(false, true)
		api.nvim_win_set_buf(win, buf)
		vim.bo[buf].bufhidden = "hide"
		vim.bo[buf].swapfile = false
		local job = vim.fn.termopen(command, {
			cwd = root,
		})
		if job <= 0 then
			vim.notify("Could not start " .. kind .. " terminal", vim.log.levels.ERROR)
			hide_panel()
			return
		end
		terminals[kind] = { buf = buf, job = job, root = root }
		if entry and entry.buf and api.nvim_buf_is_valid(entry.buf) and not api.nvim_buf_is_loaded(entry.buf) then
			api.nvim_buf_delete(entry.buf, { force = true })
		end
	end

	api.nvim_set_current_win(win)
	vim.cmd("startinsert")
end

local function toggle_terminal()
	if valid_window(panel_win) and panel_kind == "shell" then
		hide_panel()
		return
	end
	show_terminal("shell", { vim.o.shell })
end

local function close_lf_sidebar()
	local state = lf_state
	if not state then
		return
	end
	lf_state = nil
	if state.job and job_running(state.job) then
		vim.fn.jobstop(state.job)
	end
	if valid_window(state.win) then
		api.nvim_win_close(state.win, true)
	end
	vim.fn.delete(state.selection)
end

local function toggle_lf_sidebar()
	if vim.fn.executable("lf") ~= 1 then
		vim.notify("lf is not on PATH", vim.log.levels.ERROR)
		return
	end
	if lf_state then
		close_lf_sidebar()
		return
	end

	local origin = api.nvim_get_current_win()
	local root = current_root()
	local selection = vim.fn.tempname()
	vim.cmd("topleft 34vnew")
	local lf_win = api.nvim_get_current_win()
	local lf_buf = api.nvim_get_current_buf()
	vim.bo[lf_buf].bufhidden = "wipe"
	vim.bo[lf_buf].swapfile = false
	vim.wo[lf_win].number = false
	vim.wo[lf_win].relativenumber = false
	vim.wo[lf_win].signcolumn = "no"

	local job = vim.fn.termopen({ "lf", "-selection-path", selection, root }, {
		cwd = root,
		on_exit = function()
			vim.schedule(function()
				if not lf_state or lf_state.selection ~= selection then
					return
				end
				lf_state = nil
				local selected = vim.fn.readfile(selection)
				vim.fn.delete(selection)
				if valid_window(lf_win) then
					api.nvim_win_close(lf_win, true)
				end
				if #selected == 0 or not valid_window(origin) then
					return
				end
				api.nvim_set_current_win(origin)
				local first = selected[1]
				if not vim.startswith(first, "/") then
					first = vim.fs.joinpath(root, first)
				end
				vim.cmd("edit " .. vim.fn.fnameescape(first))
				for i = 2, #selected do
					local path = selected[i]
					if not vim.startswith(path, "/") then
						path = vim.fs.joinpath(root, path)
					end
					vim.cmd("argadd " .. vim.fn.fnameescape(path))
				end
			end)
		end,
	})
	if job <= 0 then
		vim.fn.delete(selection)
		if valid_window(lf_win) then
			api.nvim_win_close(lf_win, true)
		end
		vim.notify("Could not start lf", vim.log.levels.ERROR)
		return
	end
	lf_state = {
		win = lf_win,
		job = job,
		selection = selection,
	}
	vim.cmd("startinsert")
end

local function toggle_magit()
	local open = false
	for _, win in ipairs(api.nvim_list_wins()) do
		local buf = api.nvim_win_get_buf(win)
		if api.nvim_get_option_value("filetype", { buf = buf }) == "magit" then
			open = true
			api.nvim_win_close(win, true)
		end
	end
	if not open and vim.fn.exists(":Magit") == 2 then
		vim.cmd("Magit")
	end
end

local function stop_html_preview(silent)
	local state = html_preview
	if not state then
		return
	end
	html_preview = nil
	if job_running(state.job) then
		vim.fn.jobstop(state.job)
	end
	if not silent then
		vim.notify("HTML preview server stopped")
	end
end

local function url_encode_path(path)
	return (path:gsub("([^%w%-%._~/])", function(char)
		return string.format("%%%02X", char:byte())
	end))
end

local function arrange_preview_side_by_side()
	if vim.fn.executable("xdotool") == 1 then
		vim.fn.system({ "xdotool", "key", "--clearmodifiers", "super+t" })
	end
end

local function html_preview_target(buf)
	local file = api.nvim_buf_get_name(buf)
	if file == "" or not file:match("%.html?$") then
		vim.notify("Open an .html or .htm file first", vim.log.levels.WARN)
		return
	end
	if vim.bo[buf].modified then
		vim.cmd("write")
	end

	file = vim.fn.fnamemodify(file, ":p")
	local file_dir = vim.fs.dirname(file)
	local root = vim.fs.root(file_dir, {
		"package.json",
		"vite.config.js",
		"vite.config.ts",
		"webpack.config.js",
		".git",
	}) or file_dir
	local relative = vim.fs.relpath(root, file)
	if not relative then
		root = file_dir
		relative = vim.fs.basename(file)
	end
	return root, file, url_encode_path(relative)
end

local function open_html_preview(url)
	arrange_preview_side_by_side()
	local browser = vim.fn.exepath("zen-browser-optimized")
	local command = browser ~= "" and { browser, "--new-window", url } or { "xdg-open", url }
	local job = vim.fn.jobstart(command, {
		detach = true,
		stdout = "null",
		stderr = "null",
	})
	if job <= 0 then
		vim.notify("Could not open the HTML preview in the default browser", vim.log.levels.ERROR)
	end
end

local function tex_preview_target(buf)
	local ok, target = pcall(api.nvim_buf_call, buf, function()
		return vim.fn.eval("get(get(b:, 'vimtex', {}), 'tex', '')")
	end)
	if not ok or target == "" then
		target = api.nvim_buf_get_name(buf)
	end
	return vim.fn.fnamemodify(target, ":p")
end

local function compile_tex_preview(buf, target, open_viewer)
	if vim.fn.executable("compiler") ~= 1 then
		vim.notify("LaTeX preview needs the compiler command", vim.log.levels.ERROR)
		return
	end

	local key = vim.fn.resolve(target)
	local entry = tex_preview_builds[key]
	if entry and entry.running then
		entry.pending = true
		entry.open_viewer = entry.open_viewer or open_viewer
		entry.buf = buf
		return
	end

	entry = entry or {}
	entry.buf = buf
	entry.running = true
	entry.pending = false
	entry.open_viewer = entry.open_viewer or open_viewer
	tex_preview_builds[key] = entry

	local ok, err = pcall(vim.system, { "compiler", key }, {
		cwd = vim.fs.dirname(key),
		text = true,
	}, function(result)
		vim.schedule(function()
			local current = tex_preview_builds[key]
			if not current then
				return
			end
			current.running = false

			local pdf = key:gsub("%.[^%.]+$", ".pdf")
			if result.code == 0 and vim.fn.filereadable(pdf) == 1 then
				if current.open_viewer and api.nvim_buf_is_valid(current.buf) then
					local viewed = pcall(api.nvim_buf_call, current.buf, function()
						if vim.fn.exists(":VimtexView") == 2 then
							vim.cmd("VimtexView")
						else
							local job = vim.fn.jobstart({ "zathura", pdf }, {
								detach = true,
								stdout = "null",
								stderr = "null",
							})
							if job <= 0 then
								error("Could not open the LaTeX PDF in Zathura")
							end
						end
					end)
					if not viewed then
						vim.notify("Could not open the LaTeX PDF in Zathura", vim.log.levels.ERROR)
					else
						current.open_viewer = false
					end
				end
			else
				vim.notify("LaTeX build failed; check the .log file beside the source", vim.log.levels.ERROR)
			end

			if current.pending then
				current.pending = false
				compile_tex_preview(current.buf, key, current.open_viewer)
			end
		end)
	end)
	if not ok then
		entry.running = false
		vim.notify("Could not start LaTeX compilation: " .. tostring(err), vim.log.levels.ERROR)
	end
end

local function toggle_html_preview()
		if vim.fn.executable("python3") ~= 1
			or (vim.fn.executable("zen-browser-optimized") ~= 1 and vim.fn.executable("xdg-open") ~= 1) then
		vim.notify("HTML preview needs python3 and xdg-open", vim.log.levels.ERROR)
		return
	end

	local root, file, relative = html_preview_target(api.nvim_get_current_buf())
	if not root then
		return
	end

	if html_preview and job_running(html_preview.job) then
		if html_preview.root == root then
			if html_preview.file == file then
				stop_html_preview(false)
			else
				html_preview.file = file
				html_preview.url = string.format("http://127.0.0.1:%d/%s", html_preview.port, relative)
				open_html_preview(html_preview.url)
			end
			return
		end
		stop_html_preview(true)
	elseif html_preview then
		html_preview = nil
	end

	local port_text = vim.fn.system({
		"python3",
		"-c",
		"import socket; s=socket.socket(); s.bind(('127.0.0.1', 0)); print(s.getsockname()[1]); s.close()",
	})
	local port = tonumber(vim.trim(port_text))
	if vim.v.shell_error ~= 0 or not port then
		vim.notify("Could not select a local port for the HTML preview", vim.log.levels.ERROR)
		return
	end

	local url = string.format("http://127.0.0.1:%d/%s", port, relative)
	local job = vim.fn.jobstart({
		"python3",
		"-m",
		"http.server",
		tostring(port),
		"--bind",
		"127.0.0.1",
		"--directory",
		root,
	}, {
		cwd = root,
		stdout = "null",
		stderr = "null",
		on_exit = function(exited_job, code)
			vim.schedule(function()
				if html_preview and html_preview.job == exited_job then
					html_preview = nil
					if code ~= 0 then
						vim.notify("HTML preview server exited", vim.log.levels.WARN)
					end
				end
			end)
		end,
	})
	if job <= 0 then
		vim.notify("Could not start the HTML preview server", vim.log.levels.ERROR)
		return
	end

	html_preview = { job = job, root = root, file = file, port = port, url = url }
	vim.defer_fn(function()
		if html_preview and html_preview.job == job and job_running(job) then
			open_html_preview(url)
			vim.notify("Serving HTML locally: " .. url)
		end
	end, 300)
end

local function preview_current_file()
	local buf = api.nvim_get_current_buf()
	local file = api.nvim_buf_get_name(buf)
	local filetype = vim.bo[buf].filetype
	local extension = file:match("%.([^%.]+)$")

	if filetype == "markdown" or filetype == "vimwiki"
		or extension == "md" or extension == "markdown" or extension == "mdown" then
		if file == "" then
			vim.notify("Save the Markdown file before previewing it", vim.log.levels.WARN)
			return
		end
		if vim.bo[buf].modified then
			vim.cmd("write")
		end
		if vim.fn.executable("compiler") ~= 1 or vim.fn.executable("lowdown") ~= 1
			or vim.fn.executable("groff") ~= 1 or vim.fn.executable("zathura") ~= 1 then
			vim.notify("Markdown PDF preview needs compiler, lowdown, groff, and zathura", vim.log.levels.ERROR)
			return
		end

		if markdown_preview_builds[file] then
			vim.notify("Markdown PDF preview is already building")
			return
		end
		markdown_preview_builds[file] = true

		local pdf = file:gsub("%.[^%.]+$", ".pdf")
		local ok, err = pcall(vim.system, { "compiler", file }, {
			cwd = vim.fs.dirname(file),
			text = true,
		}, function(result)
			vim.schedule(function()
				markdown_preview_builds[file] = nil
				if result.code ~= 0 or vim.fn.filereadable(pdf) ~= 1 then
					local detail = vim.trim((result.stderr or "") ~= "" and result.stderr or result.stdout or "")
					vim.notify("Markdown-to-PDF conversion failed" .. (detail ~= "" and (":\n" .. detail) or ""), vim.log.levels.ERROR)
					return
				end
				arrange_preview_side_by_side()
				local job = vim.fn.jobstart({ "zathura", pdf }, {
					detach = true,
					stdout = "null",
					stderr = "null",
				})
				if job <= 0 then
					vim.notify("Could not open the Markdown PDF in Zathura", vim.log.levels.ERROR)
				end
			end)
		end)
		if not ok then
			markdown_preview_builds[file] = nil
			vim.notify("Could not start Markdown PDF conversion: " .. tostring(err), vim.log.levels.ERROR)
		end
		return
	end

	if filetype == "html" or extension == "html" or extension == "htm" then
		toggle_html_preview()
		return
	end

	if filetype == "tex" or filetype == "plaintex" or extension == "tex" then
		if file == "" then
			vim.notify("Save the LaTeX file before previewing it", vim.log.levels.WARN)
			return
		end
		if vim.fn.executable("zathura") ~= 1 then
			vim.notify("LaTeX preview needs Zathura", vim.log.levels.ERROR)
			return
		end
		if vim.bo[buf].modified then
			vim.cmd("write")
		end
		vim.b[buf].larbs_tex_live_preview = true
		arrange_preview_side_by_side()
		compile_tex_preview(buf, tex_preview_target(buf), true)
		vim.notify("Live LaTeX preview enabled; save with Ctrl-S to rebuild")
		return
	end

	vim.notify("Preview supports Markdown, HTML, and LaTeX files", vim.log.levels.WARN)
end

local function is_auxiliary_window(win)
	if win == panel_win or (lf_state and win == lf_state.win) then
		return true
	end
	if not valid_window(win) then
		return false
	end
	local buf = api.nvim_win_get_buf(win)
	return api.nvim_get_option_value("filetype", { buf = buf }) == "magit"
end

local function has_main_window()
	for _, win in ipairs(api.nvim_list_wins()) do
		if not is_auxiliary_window(win) then
			return true
		end
	end
	return false
end

local function quit_after_last_main_window_closed()
	if quitting_after_last_main_window or has_main_window() then
		return
	end
	quitting_after_last_main_window = true

	-- Stop picker and panel jobs before Neovim exits, so auxiliary terminals do
	-- not leave a running job behind or keep the UI open after the editor closes.
	local state = lf_state
	lf_state = nil
	if state then
		if state.job and job_running(state.job) then
			vim.fn.jobstop(state.job)
		end
		vim.fn.delete(state.selection)
	end
	for _, entry in pairs(terminals) do
		if entry.job and job_running(entry.job) then
			vim.fn.jobstop(entry.job)
		end
	end
	panel_win, panel_kind = nil, nil

	local ok = pcall(vim.cmd, "qa")
	if not ok then
		quitting_after_last_main_window = false
	end
end

function M.setup()
	vim.opt.completeopt = { "menu", "menuone", "noselect" }
	vim.opt.updatetime = 300
	vim.opt.signcolumn = "yes"
	vim.keymap.set("n", "<C-s>", "<cmd>update<cr>", { desc = "Save current file" })
	vim.keymap.set("i", "<C-s>", "<C-o>:update<CR>", { desc = "Save current file" })

	vim.api.nvim_create_user_command("ToggleTerminal", toggle_terminal, { force = true })
	vim.api.nvim_create_user_command("LfSidebar", toggle_lf_sidebar, { force = true })
	vim.api.nvim_create_user_command("HtmlPreview", toggle_html_preview, { force = true })
	vim.api.nvim_create_user_command("HtmlPreviewStop", function() stop_html_preview(false) end, { force = true })

	vim.keymap.set("n", "<M-t>", toggle_terminal, { desc = "Toggle terminal panel" })
	vim.keymap.set("n", "<M-g>", toggle_magit, { desc = "Toggle Git review" })
	vim.keymap.set("n", "<M-e>", toggle_lf_sidebar, { desc = "Toggle LF file sidebar" })
	vim.keymap.set("n", "<M-n>", toggle_lf_sidebar, { desc = "Toggle LF file sidebar" })
	vim.keymap.set("n", "<M-p>", preview_current_file, { desc = "Preview current document" })
	vim.keymap.set("t", "<M-t>", toggle_terminal, { desc = "Toggle terminal panel" })
	vim.keymap.set("t", "<M-e>", close_lf_sidebar, { desc = "Close LF file sidebar" })
	vim.keymap.set("t", "<M-n>", close_lf_sidebar, { desc = "Close LF file sidebar" })

	local reload_group = vim.api.nvim_create_augroup("larbs_nvim_external_reload", { clear = true })
	vim.api.nvim_create_autocmd({ "BufEnter", "FocusGained" }, {
		group = reload_group,
		command = "silent! checktime",
	})

	local tex_preview_group = api.nvim_create_augroup("larbs_nvim_tex_live_preview", { clear = true })
	api.nvim_create_autocmd("BufWritePost", {
		group = tex_preview_group,
		pattern = "*.tex",
		callback = function(args)
			if vim.b[args.buf].larbs_tex_live_preview then
				compile_tex_preview(args.buf, tex_preview_target(args.buf), false)
			end
		end,
	})

	local lifecycle_group = api.nvim_create_augroup("larbs_nvim_window_lifecycle", { clear = true })
	api.nvim_create_autocmd("WinClosed", {
		group = lifecycle_group,
		callback = function()
			vim.schedule(quit_after_last_main_window_closed)
		end,
	})
	api.nvim_create_autocmd("VimLeavePre", {
		group = lifecycle_group,
		callback = function()
			stop_html_preview(true)
		end,
	})

	local lsp_group = vim.api.nvim_create_augroup("larbs_nvim_lsp", { clear = true })
	vim.api.nvim_create_autocmd("LspAttach", {
		group = lsp_group,
		callback = function(event)
			local opts = { buffer = event.buf, silent = true }
			vim.keymap.set("n", "<M-l>r", vim.lsp.buf.rename, vim.tbl_extend("force", opts, { desc = "Rename symbol" }))
			vim.keymap.set("n", "<M-l>a", vim.lsp.buf.code_action, vim.tbl_extend("force", opts, { desc = "Code action" }))
			vim.keymap.set("n", "<M-l>d", vim.diagnostic.open_float, vim.tbl_extend("force", opts, { desc = "Show diagnostic" }))
		end,
	})

	if vim.fn.executable("rust-analyzer") == 1 then
		vim.lsp.config("rust_analyzer", {
			cmd = { "rust-analyzer" },
			filetypes = { "rust" },
			root_markers = { { "Cargo.toml", "rust-project.json" }, ".git" },
		})
		vim.lsp.enable("rust_analyzer")
	end
end

return M
