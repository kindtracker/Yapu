local Prefix = ""
local CFlags = "-O0 -g -nostdlib -nostdinc -I. -ILibc"
local LDFlags = "-O0 -g -nostdlib -lgcc"

local CCompiler = Prefix .. "ccache arm-none-eabi-gcc"
local Linker = Prefix .. "ccache arm-none-eabi-gcc"

local Output = "linuxium.elf"

local CFiles = {
	"Source/Main.c",
	"Libc/stdio.c",
	"Drivers/Uart.c",
}

local function Run(Command, ...)
	Command = string.format(Command, ...)
	print(Command)

	local Success = os.execute(Command)

	if Success ~= true and Success ~= 0 then
		os.exit(1)
	end
end

local ObjectFiles = {}
local Commands = {}

Run("rm -rf Build")
Run("mkdir -p Build")

for _, CFile in ipairs(CFiles) do
	local ObjectFile = "Build/" .. CFile .. ".o"
	local Folder = CFile:match("(.+)/[^/]+$")

	Run("mkdir -p Build/%s", Folder)

	local Command = string.format("%s %s -c %s -o %s", CCompiler, CFlags, CFile, ObjectFile)

	table.insert(ObjectFiles, ObjectFile)
	table.insert(Commands, Command)
end

Run("mkdir -p Build")

local Script = io.open("Build/Compile.sh", "w")

Script:write("#!/bin/sh\n")
Script:write("STATUS=0\n")

for _, Command in ipairs(Commands) do
	Script:write(string.format("echo %s; %s &\n", Command, Command))
end

Script:write([[
for PID in $(jobs -p); do
  wait "$PID" || STATUS=1
done

exit "$STATUS"
]])

Script:close()

Run("nice -n 20 sh Build/Compile.sh")

ObjectFiles = table.concat(ObjectFiles, " ")

Run("%s %s %s -o %s", Linker, ObjectFiles, LDFlags, Output)
