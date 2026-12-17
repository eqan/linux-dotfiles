local M = {}

local api = vim.api
local terminals = {}
local selected_terminal
local panel_win
local panel_wins = {}
local lf_state
local file_picker_state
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
	local buf = api.nvim_get_current_buf()
	for _, entry in ipairs(terminals) do
		if entry.buf == buf and entry.root then
			return entry.root
		end
	end
	return project_root(buf)
end

local function current_file_directory()
	local buf = api.nvim_get_current_buf()
	if vim.bo[buf].buftype == "terminal" then
		return current_root()
	end
	local name = api.nvim_buf_get_name(buf)
	if name ~= "" and vim.fn.isdirectory(name) == 0 then
		return vim.fn.fnamemodify(name, ":p:h")
	end
	return current_root()
end

local function job_running(job)
	return job and job > 0 and vim.fn.jobwait({ job }, 0)[1] == -1
end

local function running_terminals()
	local active = {}
	for _, entry in ipairs(terminals) do
		if job_running(entry.job) then
			active[#active + 1] = entry
		end
	end
	return active
end

local function update_terminal_winbars()
	local active = running_terminals()
	local visible_count = 0
	for _, win in ipairs(panel_wins) do
		if valid_window(win) then
			visible_count = visible_count + 1
		end
	end
	local view_label = visible_count > 1 and "Split view" or "Single view"
	local positions = {}
	for index, entry in ipairs(active) do
		positions[entry] = index
	end

	for _, entry in ipairs(terminals) do
		if api.nvim_buf_is_valid(entry.buf) then
			local index = positions[entry]
			local label
			if index then
				local key = index <= 9 and ("Alt+" .. index) or (index == 10 and "Alt+0" or "no direct key")
				label = (" Terminal %d/%d | %s | %s "):format(index, #active, view_label, key)
			else
				label = " Terminal exited | close with :q "
			end
			for _, win in ipairs(vim.fn.win_findbuf(entry.buf)) do
				if valid_window(win) then
					vim.wo[win].winbar = label
				end
			end
		end
	end
end

local function start_terminal_in_window(win, root, command)
	local previous_buf = api.nvim_win_get_buf(win)
	local buf = api.nvim_create_buf(false, true)
	api.nvim_win_set_buf(win, buf)
	api.nvim_set_current_win(win)
	vim.bo[buf].bufhidden = "hide"
	vim.bo[buf].swapfile = false
	vim.keymap.set("n", "<M-k>", "<C-y>", { buffer = buf, desc = "Scroll terminal up one line" })
	vim.keymap.set("n", "<M-j>", "<C-e>", { buffer = buf, desc = "Scroll terminal down one line" })

	local entry = {
		buf = buf,
		root = root,
	}
	entry.view = { mode = "single", entries = { entry } }
	local job = vim.fn.termopen(command or { vim.o.shell }, {
		cwd = root,
		on_exit = function(job_id)
			vim.schedule(function()
				if entry.job ~= job_id then
					return
				end
				update_terminal_winbars()
			end)
		end,
	})
	if job <= 0 then
		api.nvim_win_set_buf(win, previous_buf)
		return nil
	end
	entry.job = job
	terminals[#terminals + 1] = entry
	update_terminal_winbars()
	return entry
end

local function visible_panel_windows()
	local visible = {}
	for _, win in ipairs(panel_wins) do
		if valid_window(win) then
			visible[#visible + 1] = win
		end
	end
	panel_wins = visible
	if not valid_window(panel_win) then
		panel_win = visible[1]
	end
	return visible
end

local function is_panel_window(win)
	for _, candidate in ipairs(visible_panel_windows()) do
		if win == candidate then
			return true
		end
	end
	return false
end

local function panel_target_window()
	local visible = visible_panel_windows()
	if #visible == 0 then
		return nil
	end
	local current = api.nvim_get_current_win()
	if is_panel_window(current) then
		return current
	end
	return panel_win or visible[1]
end

local function set_panel_window_options(win)
	vim.wo[win].winfixheight = true
	vim.wo[win].winfixwidth = false
	vim.wo[win].number = false
	vim.wo[win].relativenumber = false
	vim.wo[win].signcolumn = "no"
end

local function open_panel()
	local visible = visible_panel_windows()
	if #visible > 0 then
		return panel_win or visible[1]
	end

	vim.cmd("botright 15split")
	panel_win = api.nvim_get_current_win()
	panel_wins = { panel_win }
	set_panel_window_options(panel_win)
	return panel_win
end

local function hide_panel()
	local visible = visible_panel_windows()
	for index = #visible, 1, -1 do
		local win = visible[index]
		if valid_window(win) then
			local tab = api.nvim_win_get_tabpage(win)
			if #api.nvim_tabpage_list_wins(tab) > 1 then
				api.nvim_win_close(win, true)
			else
				api.nvim_win_set_buf(win, api.nvim_create_buf(true, false))
			end
		end
	end
	panel_win, panel_wins = nil, {}
end

local function collapse_panel_to(win)
	local visible = visible_panel_windows()
	for _, other_win in ipairs(visible) do
		if other_win ~= win and valid_window(other_win) then
			api.nvim_win_close(other_win, true)
		end
	end
	panel_win, panel_wins = win, { win }
	set_panel_window_options(win)
	api.nvim_set_current_win(win)
end

local function terminal_for_buffer(buf)
	for _, entry in ipairs(terminals) do
		if entry.buf == buf and job_running(entry.job) then
			return entry
		end
	end
end

local function show_terminal(entry)
	if not entry or not job_running(entry.job) then
		return false
	end

	local view_entries = {}
	if entry.view and entry.view.mode == "split" then
		for _, member in ipairs(entry.view.entries) do
			if job_running(member.job) then
				view_entries[#view_entries + 1] = member
			end
		end
	end

	if #view_entries < 2 then
		entry.view = { mode = "single", entries = { entry } }
		local win = panel_target_window() or open_panel()
		collapse_panel_to(win)
		api.nvim_win_set_buf(win, entry.buf)
		selected_terminal = entry
		update_terminal_winbars()
		vim.cmd("startinsert")
		return true
	end

	local wins = visible_panel_windows()
	if #wins == 0 then
		wins = { open_panel() }
	end
	if #wins == 1 then
		local first_win = wins[1]
		api.nvim_set_current_win(first_win)
		vim.cmd("rightbelow vsplit")
		local second_win = api.nvim_get_current_win()
		set_panel_window_options(second_win)
		wins = { first_win, second_win }
	elseif #wins > 2 then
		for index = #wins, 3, -1 do
			api.nvim_win_close(wins[index], true)
		end
		wins = { wins[1], wins[2] }
	end

	panel_win, panel_wins = wins[1], wins
	set_panel_window_options(wins[1])
	set_panel_window_options(wins[2])
	api.nvim_win_set_buf(wins[1], view_entries[1].buf)
	api.nvim_win_set_buf(wins[2], view_entries[2].buf)
	local selected_win = view_entries[1] == entry and wins[1] or wins[2]
	selected_terminal = entry
	api.nvim_set_current_win(selected_win)
	update_terminal_winbars()
	vim.cmd("startinsert")
	return true
end

local function open_terminal_session()
	local root = current_root()
	local win = panel_target_window() or open_panel()
	collapse_panel_to(win)
	local entry = start_terminal_in_window(win, root)
	if not entry then
		vim.notify("Could not start terminal", vim.log.levels.ERROR)
		return
	end
	selected_terminal = entry
	api.nvim_set_current_win(win)
	update_terminal_winbars()
	vim.cmd("startinsert")
end

local function split_terminal_panel()
	local visible = visible_panel_windows()
	if #visible >= 2 then
		vim.notify("Terminal panel already has two panes", vim.log.levels.INFO)
		return
	end

	local win = panel_target_window() or open_panel()
	local entry = terminal_for_buffer(api.nvim_win_get_buf(win))
	if not entry or not job_running(entry.job) then
		entry = selected_terminal
		if not entry or not job_running(entry.job) then
			local active = running_terminals()
			entry = active[#active]
		end
		if entry then
			api.nvim_win_set_buf(win, entry.buf)
		else
			entry = start_terminal_in_window(win, current_root())
			if not entry then
				hide_panel()
				vim.notify("Could not start terminal", vim.log.levels.ERROR)
				return
			end
		end
	end
	selected_terminal = entry

	api.nvim_set_current_win(win)
	vim.cmd("rightbelow vsplit")
	local split_win = api.nvim_get_current_win()
	panel_wins[#panel_wins + 1] = split_win
	set_panel_window_options(split_win)
	local split_entry = start_terminal_in_window(split_win, entry.root or current_root())
	if not split_entry then
		api.nvim_win_close(split_win, true)
		visible_panel_windows()
		api.nvim_set_current_win(win)
		vim.notify("Could not start split terminal", vim.log.levels.ERROR)
		return
	end
	selected_terminal = split_entry
	local old_view = entry.view
	if old_view and old_view.mode == "split" then
		for _, member in ipairs(old_view.entries) do
			if member ~= entry and member.view == old_view then
				member.view = { mode = "single", entries = { member } }
			end
		end
	end
	local split_view = { mode = "split", entries = { entry, split_entry } }
	entry.view, split_entry.view = split_view, split_view
	update_terminal_winbars()
	vim.cmd("startinsert")
end

local function toggle_terminal()
	if #visible_panel_windows() > 0 then
		hide_panel()
		return
	end
	local entry = selected_terminal
	if not entry or not job_running(entry.job) then
		local active = running_terminals()
		entry = active[#active]
	end
	if entry then
		show_terminal(entry)
	else
		open_terminal_session()
	end
end

local function focus_terminal(index)
	local active = running_terminals()
	local entry = active[index]
	if not entry then
		vim.notify(("Terminal %d is not open (%d running)"):format(index, #active), vim.log.levels.INFO)
		return
	end
	show_terminal(entry)
end

local function cycle_terminal_session(direction)
	local active = running_terminals()
	if #active == 0 then
		vim.notify("No running terminal sessions", vim.log.levels.INFO)
		return
	end

	local current = terminal_for_buffer(api.nvim_get_current_buf()) or selected_terminal
	local current_index
	for index, entry in ipairs(active) do
		if entry == current then
			current_index = index
			break
		end
	end
	if not current_index then
		current_index = direction > 0 and 0 or 1
	end
	local next_index = ((current_index - 1 + direction) % #active) + 1
	show_terminal(active[next_index])
end

local function terminal_buffer_text(buf)
	local lines = api.nvim_buf_get_lines(buf, 0, -1, false)
	return table.concat(lines, "\n")
end

local function copy_terminal_buffer()
	local buf = api.nvim_get_current_buf()
	if vim.bo[buf].buftype ~= "terminal" then
		vim.notify("The current buffer is not a terminal", vim.log.levels.WARN)
		return
	end

	vim.fn.setreg("+", terminal_buffer_text(buf))
	vim.notify("Terminal buffer copied to the clipboard", vim.log.levels.INFO)
end

local function copy_terminal_output()
	local buf = api.nvim_get_current_buf()
	if vim.bo[buf].buftype ~= "terminal" then
		vim.notify("The current buffer is not a terminal", vim.log.levels.WARN)
		return
	end

	local text = terminal_buffer_text(buf)
	if vim.fn.executable("st-copyout") ~= 1 then
		vim.fn.setreg("+", text)
		vim.notify("st-copyout is unavailable; terminal buffer copied instead", vim.log.levels.WARN)
		return
	end

	local job = vim.fn.jobstart({ "st-copyout" }, {
		stdin = "pipe",
		on_exit = function(_, code)
			if code ~= 0 then
				vim.schedule(function()
					vim.notify("Could not open the terminal-output picker", vim.log.levels.ERROR)
				end)
			end
		end,
	})
	if job <= 0 then
		vim.notify("Could not start the terminal-output picker", vim.log.levels.ERROR)
		return
	end
	vim.fn.chansend(job, text .. "\n")
	vim.fn.chanclose(job, "stdin")
end

local function terminal_runs_claude(buf)
	local entry = terminal_for_buffer(buf)
	if not entry then
		return false
	end

	local processes = {}
	for _, line in ipairs(vim.fn.systemlist({ "ps", "-eo", "pid=,ppid=,args=" })) do
		local pid, ppid, args = line:match("^%s*(%d+)%s+(%d+)%s+(.+)$")
		if pid and ppid then
			processes[tonumber(pid)] = { parent = tonumber(ppid), args = args:lower() }
		end
	end

	local pid = vim.fn.jobpid(entry.job)
	while pid and pid > 0 do
		local process = processes[pid]
		if not process then
			return false
		end
		if process.args:find("claude", 1, true) then
			return true
		end
		pid = process.parent
	end
	return false
end

local function copy_claude_output()
	local buf = api.nvim_get_current_buf()
	local entry = terminal_for_buffer(buf)
	if entry and terminal_runs_claude(buf) then
		vim.fn.chansend(entry.job, "/copy\n")
		return
	end
	vim.notify("Ctrl+o is reserved for Claude Code; use Alt+o for terminal output", vim.log.levels.INFO)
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

local function resize_lf_sidebar(delta)
	if not lf_state or not valid_window(lf_state.win) then
		vim.notify("The LF sidebar is not open", vim.log.levels.INFO)
		return
	end

	local width = api.nvim_win_get_width(lf_state.win)
	local minimum = 20
	local maximum = math.max(minimum, vim.o.columns - 20)
	local target = math.max(minimum, math.min(maximum, width + delta))
	api.nvim_win_set_width(lf_state.win, target)
end

local function find_file()
	if vim.fn.executable("fzf") ~= 1 then
		vim.notify("fzf is not on PATH", vim.log.levels.ERROR)
		return
	end
	if file_picker_state then
		local state = file_picker_state
		file_picker_state = nil
		if state.job and job_running(state.job) then
			vim.fn.jobstop(state.job)
		end
		if valid_window(state.win) then
			api.nvim_win_close(state.win, true)
		end
		vim.fn.delete(state.selection)
		return
	end

	local origin = api.nvim_get_current_win()
	local root = vim.fn.getcwd()
	local selection = vim.fn.tempname()
	vim.cmd("botright 12new")
	local picker_win = api.nvim_get_current_win()
	local picker_buf = api.nvim_get_current_buf()
	vim.bo[picker_buf].bufhidden = "wipe"
	vim.bo[picker_buf].swapfile = false
	vim.wo[picker_win].number = false
	vim.wo[picker_win].relativenumber = false
	vim.wo[picker_win].signcolumn = "no"
	vim.keymap.set("t", "<C-j>", "<Down>", { buffer = picker_buf, nowait = true, silent = true })
	vim.keymap.set("t", "<C-k>", "<Up>", { buffer = picker_buf, nowait = true, silent = true })

	local job = vim.fn.termopen({ "sh", "-c", [[
		find -L "$1" -type f -not -path '*/.git/*' -print 2>/dev/null |
			fzf --height=100% --layout=reverse --border >"$2"
	]], "larbs-file-picker", root, selection }, {
		cwd = root,
		on_exit = function()
			vim.schedule(function()
				if not file_picker_state or file_picker_state.selection ~= selection then
					return
				end
				file_picker_state = nil
				local selected = vim.fn.readfile(selection)
				vim.fn.delete(selection)
				if valid_window(picker_win) then
					api.nvim_win_close(picker_win, true)
				end
				if #selected == 0 or not valid_window(origin) then
					return
				end
				api.nvim_set_current_win(origin)
				vim.cmd("edit " .. vim.fn.fnameescape(selected[1]))
			end)
		end,
	})
	if job <= 0 then
		vim.fn.delete(selection)
		if valid_window(picker_win) then
			api.nvim_win_close(picker_win, true)
		end
		vim.notify("Could not start fzf", vim.log.levels.ERROR)
		return
	end
	file_picker_state = {
		job = job,
		selection = selection,
		win = picker_win,
	}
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
	local root = current_file_directory()
	local selection = vim.fn.tempname()
	vim.cmd("topleft 34vnew")
	local lf_win = api.nvim_get_current_win()
	local lf_buf = api.nvim_get_current_buf()
	vim.bo[lf_buf].bufhidden = "wipe"
	vim.bo[lf_buf].swapfile = false
	vim.wo[lf_win].number = false
	vim.wo[lf_win].relativenumber = false
	vim.wo[lf_win].signcolumn = "no"

	local job = vim.fn.termopen({ "lf", "-command", "set preview false", "-selection-path", selection, root }, {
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
	local browser = vim.fn.exepath("glide-browser-optimized")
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

local function compile_markdown_preview(entry, open_viewer)
	if not entry.enabled then
		return
	end
	local required = { "compiler", "lowdown", "groff", "zathura" }
	for _, command in ipairs(required) do
		if vim.fn.executable(command) ~= 1 then
			vim.notify("Markdown PDF preview needs " .. table.concat(required, ", "), vim.log.levels.ERROR)
			return
		end
	end

	entry.open_viewer = entry.open_viewer or open_viewer
	if entry.running then
		entry.pending = true
		return
	end

	local file = entry.file
	local pdf = file:gsub("%.[^%.]+$", ".pdf")
	entry.running = true
	entry.pending = false
	local ok, job = pcall(vim.system, { "compiler", file }, {
		cwd = vim.fs.dirname(file),
		text = true,
	}, function(result)
		vim.schedule(function()
			if markdown_preview_builds[file] ~= entry or not entry.enabled then
				return
			end
			entry.running = false
			entry.job = nil

			if result.code ~= 0 or vim.fn.filereadable(pdf) ~= 1 then
				local detail = vim.trim((result.stderr or "") ~= "" and result.stderr or result.stdout or "")
				vim.notify("Markdown-to-PDF conversion failed" .. (detail ~= "" and (":\n" .. detail) or ""), vim.log.levels.ERROR)
			else
				if entry.open_viewer then
					arrange_preview_side_by_side()
					local viewer = vim.fn.jobstart({ "zathura", pdf }, {
						detach = true,
						stdout = "null",
						stderr = "null",
					})
					if viewer <= 0 then
						vim.notify("Could not open the Markdown PDF in Zathura", vim.log.levels.ERROR)
					else
						entry.open_viewer = false
						entry.viewer_opened = true
						vim.notify("Live Markdown preview ready; save to rebuild the PDF")
					end
				end
			end

			if entry.pending then
				entry.pending = false
				compile_markdown_preview(entry, false)
			end
		end)
	end)
	if not ok then
		entry.running = false
		vim.notify("Could not start Markdown conversion: " .. tostring(job), vim.log.levels.ERROR)
		return
	end
	entry.job = job
end

local function start_markdown_preview(buf, file)
	local entry = markdown_preview_builds[file]
	if not entry then
		entry = { buf = buf, file = file, enabled = true, open_viewer = true }
		markdown_preview_builds[file] = entry
	else
		entry.buf = buf
	end
	vim.notify("Building live Markdown PDF preview; save to rebuild it")
	compile_markdown_preview(entry, not entry.viewer_opened)
end

local function schedule_markdown_preview_rebuild(buf)
	local file = vim.fn.fnamemodify(api.nvim_buf_get_name(buf), ":p")
	local entry = markdown_preview_builds[file]
	if not entry or not entry.enabled then
		return
	end
	if entry.ignore_save_once then
		entry.ignore_save_once = false
		return
	end
	entry.buf = buf
	entry.save_revision = (entry.save_revision or 0) + 1
	local revision = entry.save_revision
	vim.defer_fn(function()
		if markdown_preview_builds[file] == entry and entry.enabled
			and entry.save_revision == revision then
			compile_markdown_preview(entry, false)
		end
	end, 350)
end

local function stop_markdown_preview(file, silent)
	local entry = markdown_preview_builds[file]
	if not entry then
		return
	end
	entry.enabled = false
	entry.save_revision = (entry.save_revision or 0) + 1
	markdown_preview_builds[file] = nil
	if not silent then
		vim.notify("Stopped live Markdown preview")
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
			or (vim.fn.executable("glide-browser-optimized") ~= 1 and vim.fn.executable("xdg-open") ~= 1) then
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
			local key = vim.fn.fnamemodify(file, ":p")
			local entry = markdown_preview_builds[key]
			if entry then
				entry.ignore_save_once = true
			end
			vim.cmd("write")
		end
		start_markdown_preview(buf, vim.fn.fnamemodify(file, ":p"))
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
	if is_panel_window(win) or (lf_state and win == lf_state.win) then
		return true
	end
	if not valid_window(win) then
		return false
	end
	local buf = api.nvim_win_get_buf(win)
	for _, entry in ipairs(terminals) do
		if entry.buf == buf then
			return true
		end
	end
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

local function stop_terminal_jobs()
	for _, entry in ipairs(terminals) do
		if job_running(entry.job) then
			vim.fn.jobstop(entry.job)
		end
	end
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
	stop_terminal_jobs()
	panel_win, panel_wins = nil, {}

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
	vim.api.nvim_create_user_command("TermSplit", open_terminal_session, { force = true })
	vim.api.nvim_create_user_command("TermVSplit", split_terminal_panel, { force = true })
	vim.api.nvim_create_user_command("LfSidebar", toggle_lf_sidebar, { force = true })
	vim.api.nvim_create_user_command("HtmlPreview", toggle_html_preview, { force = true })
	vim.api.nvim_create_user_command("HtmlPreviewStop", function() stop_html_preview(false) end, { force = true })
	vim.api.nvim_create_user_command("MarkdownPreviewStop", function()
		local file = vim.fn.fnamemodify(api.nvim_buf_get_name(api.nvim_get_current_buf()), ":p")
		stop_markdown_preview(file, false)
	end, { force = true })

	vim.keymap.set("n", "<M-`>", toggle_terminal, { desc = "Toggle terminal panel" })
	vim.keymap.set("n", "<M-T>", open_terminal_session, { desc = "Open single-pane terminal session" })
	vim.keymap.set("n", "<M-S>", split_terminal_panel, { desc = "Split terminal panel" })
	vim.keymap.set("n", "<M-g>", toggle_magit, { desc = "Toggle Git review" })
	vim.keymap.set("n", "<M-b>", toggle_lf_sidebar, { desc = "Toggle LF file sidebar" })
	vim.keymap.set("n", "<M-p>", preview_current_file, { desc = "Preview current document" })
	vim.keymap.set("n", "<C-p>", find_file, { desc = "Find and open a file" })
	vim.keymap.set("x", "<C-S-c>", '"+y', { desc = "Copy selected terminal text" })
	vim.keymap.set("t", "<M-`>", toggle_terminal, { desc = "Toggle terminal panel" })
	vim.keymap.set("t", "<M-T>", open_terminal_session, { desc = "Open single-pane terminal session" })
	vim.keymap.set("t", "<M-S>", split_terminal_panel, { desc = "Split terminal panel" })
	vim.keymap.set("t", "<M-b>", close_lf_sidebar, { desc = "Close LF file sidebar" })
	vim.keymap.set("t", "<M-h>", function() resize_lf_sidebar(-4) end, { desc = "Shrink LF sidebar" })
	vim.keymap.set("t", "<M-l>", function() resize_lf_sidebar(4) end, { desc = "Expand LF sidebar" })
	vim.keymap.set("t", "<M-k>", "<C-\\><C-n><C-y>", { desc = "Scroll terminal up one line" })
	vim.keymap.set("t", "<M-j>", "<C-\\><C-n><C-e>", { desc = "Scroll terminal down one line" })
	vim.keymap.set("t", "<M-y>", function()
		vim.cmd("stopinsert")
		copy_terminal_buffer()
	end, { desc = "Copy terminal buffer" })
	vim.keymap.set("t", "<C-S-c>", function()
		vim.cmd("stopinsert")
		copy_terminal_buffer()
	end, { desc = "Copy terminal buffer" })
	vim.keymap.set("t", "<M-o>", function()
		vim.cmd("stopinsert")
		copy_terminal_output()
	end, { desc = "Pick terminal command output to copy" })
	vim.keymap.set("t", "<C-o>", function()
		copy_claude_output()
	end, { desc = "Copy Claude's latest response" })
	for _, direction in ipairs({ "h", "l" }) do
		vim.keymap.set("t", "<C-" .. direction .. ">", "<C-\\><C-n><C-w>" .. direction, {
			desc = direction == "h" and "Move to left Neovim split" or "Move to right Neovim split",
		})
	end
	vim.keymap.set("t", "<C-j>", function() cycle_terminal_session(1) end, { desc = "Next terminal session" })
	vim.keymap.set("t", "<C-k>", function() cycle_terminal_session(-1) end, { desc = "Previous terminal session" })
	for index = 1, 9 do
		local terminal_index = index
		local key = "<M-" .. index .. ">"
		vim.keymap.set("n", key, function() focus_terminal(terminal_index) end, { desc = "Show terminal session " .. index })
		vim.keymap.set("t", key, function() focus_terminal(terminal_index) end, { desc = "Show terminal session " .. index })
	end
	vim.keymap.set("n", "<M-0>", function() focus_terminal(10) end, { desc = "Show terminal session 10" })
	vim.keymap.set("t", "<M-0>", function() focus_terminal(10) end, { desc = "Show terminal session 10" })

	local reload_group = vim.api.nvim_create_augroup("larbs_nvim_external_reload", { clear = true })
	vim.api.nvim_create_autocmd({ "BufEnter", "FocusGained" }, {
		group = reload_group,
		command = "silent! checktime",
	})

	local tex_preview_group = api.nvim_create_augroup("larbs_nvim_tex_live_preview", { clear = true })
	local markdown_preview_group = api.nvim_create_augroup("larbs_nvim_markdown_live_preview", { clear = true })
	api.nvim_create_autocmd("BufWritePost", {
		group = markdown_preview_group,
		callback = function(args)
			schedule_markdown_preview_rebuild(args.buf)
		end,
	})
	api.nvim_create_autocmd({ "BufDelete", "BufWipeout" }, {
		group = markdown_preview_group,
		callback = function(args)
			stop_markdown_preview(vim.fn.fnamemodify(args.file, ":p"), true)
		end,
	})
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
			vim.schedule(function()
				visible_panel_windows()
				update_terminal_winbars()
				quit_after_last_main_window_closed()
			end)
		end,
	})
	api.nvim_create_autocmd("VimLeavePre", {
		group = lifecycle_group,
		callback = function()
			stop_terminal_jobs()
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
