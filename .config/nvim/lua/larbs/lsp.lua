-- Add another language by registering its native Neovim LSP config in `servers`.
-- A server is enabled only when its command is available on PATH.
local M = {}

M.servers = {
	ts_ls = {
		cmd = { "typescript-language-server", "--stdio" },
		filetypes = { "javascript", "javascriptreact", "typescript", "typescriptreact" },
		root_markers = { "tsconfig.json", "jsconfig.json", "package.json", ".git" },
	},
	clangd = {
		cmd = { "clangd" },
		filetypes = { "c", "cpp", "objc", "objcpp" },
		root_markers = { "compile_commands.json", "compile_flags.txt", ".clangd", "CMakeLists.txt", ".git" },
	},
	rust_analyzer = {
		cmd = { "rust-analyzer" },
		filetypes = { "rust" },
		root_markers = { { "Cargo.toml", "rust-project.json" }, ".git" },
	},
	pylsp = {
		cmd = { "pylsp" },
		filetypes = { "python" },
		root_markers = { "pyproject.toml", "setup.py", "setup.cfg", "requirements.txt", "Pipfile", ".git" },
		settings = {
			pylsp = {
				plugins = {
					jedi_completion = { enabled = true },
					pyflakes = { enabled = true },
					pycodestyle = { enabled = true },
					mccabe = { enabled = false },
					flake8 = { enabled = false },
					pylint = { enabled = false },
				},
			},
		},
	},
}

local initialized = false

local function enable_server(name, config)
	if not config.cmd or vim.fn.executable(config.cmd[1]) ~= 1 then
		return false
	end
	vim.lsp.config(name, config)
	vim.lsp.enable(name)
	return true
end

function M.add_server(name, config)
	M.servers[name] = config
	if initialized then
		enable_server(name, config)
	end
end

local function add_identifier_completion_triggers(client)
	local provider = client.server_capabilities.completionProvider
	if type(provider) ~= "table" then
		return false
	end

	local triggers = provider.triggerCharacters or {}
	local seen = {}
	for _, character in ipairs(triggers) do
		seen[character] = true
	end
	for _, range in ipairs({ { 48, 57 }, { 65, 90 }, { 97, 122 }, { 95, 95 } }) do
		for code = range[1], range[2] do
			local character = string.char(code)
			if not seen[character] then
				table.insert(triggers, character)
				seen[character] = true
			end
		end
	end
	provider.triggerCharacters = triggers
	return true
end

function M.setup()
	if initialized then
		return
	end
	initialized = true

	vim.diagnostic.config({
		underline = true,
		virtual_text = { spacing = 2, source = "if_many" },
		severity_sort = true,
		update_in_insert = false,
		float = { border = "rounded", source = "if_many" },
	})

	local group = vim.api.nvim_create_augroup("larbs_nvim_lsp", { clear = true })
	vim.api.nvim_create_autocmd("LspAttach", {
		group = group,
		callback = function(event)
			local client = vim.lsp.get_client_by_id(event.data.client_id)
			local opts = { buffer = event.buf, silent = true }
			vim.keymap.set("n", "K", vim.lsp.buf.hover, vim.tbl_extend("force", opts, { desc = "Show symbol documentation" }))
			vim.keymap.set("n", "gd", vim.lsp.buf.definition, vim.tbl_extend("force", opts, { desc = "Go to definition" }))
			vim.keymap.set("n", "gr", vim.lsp.buf.references, vim.tbl_extend("force", opts, { desc = "Find references" }))
			vim.keymap.set("n", "<M-l>r", vim.lsp.buf.rename, vim.tbl_extend("force", opts, { desc = "Rename symbol" }))
			vim.keymap.set("n", "<M-l>a", vim.lsp.buf.code_action, vim.tbl_extend("force", opts, { desc = "Code action" }))
			vim.keymap.set("n", "<M-l>d", function()
				vim.diagnostic.open_float(nil, { border = "rounded", source = "if_many" })
			end, vim.tbl_extend("force", opts, { desc = "Show diagnostic" }))

			if client and client:supports_method("textDocument/completion")
				and add_identifier_completion_triggers(client) then
				vim.lsp.completion.enable(true, client.id, event.buf, { autotrigger = true })
			end
		end,
	})
	vim.api.nvim_create_autocmd("LspDetach", {
		group = group,
		callback = function(event)
			local client_id = event.data.client_id
			vim.schedule(function()
				local client = vim.lsp.get_client_by_id(client_id)
				if client and not next(client.attached_buffers) then
					client:stop()
				end
			end)
		end,
	})

	vim.keymap.set("i", "<C-j>", function()
		return vim.fn.pumvisible() == 1 and "<C-n>" or "<C-j>"
	end, { expr = true, desc = "Next completion suggestion" })
	vim.keymap.set("i", "<C-k>", function()
		return vim.fn.pumvisible() == 1 and "<C-p>" or "<C-k>"
	end, { expr = true, desc = "Previous completion suggestion" })

	for name, config in pairs(M.servers) do
		enable_server(name, config)
	end
end

return M
