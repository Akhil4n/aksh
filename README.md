# aksh

A custom Unix shell written in C from scratch, featuring a hand-written lexer, token-driven parser, and multi-stage pipeline executor.

## Features

- **Pipes** — multi-stage concurrent pipelines (`ls | grep .c | wc -l`)
- **Redirections** — `>`, `>>`, `<`, `2>`
- **Logical operators** — `&&`, `||`, `;`
- **Variable expansion** — `$VAR`, `$?`, `$$`, `~`
- **Builtins** — `cd`, `pwd`, `echo`, `export`, `unset`, `env`, `exit`, `help`
- **AI mode** — natural language to shell command translation via Gemini API

## Requirements

- Unix/macOS or WSL on Windows
- GNU readline:
  - macOS: `brew install readline`
  - Linux/WSL: `sudo apt install libreadline-dev`

## Build

```
make
./aksh
```

## AI Mode

Set your Gemini API key:
```
export GEMINI_API_KEY=your_key_here
```

Then inside the shell:
```
ai list all the c files in this directory and count them
```

The shell will suggest a command and ask for confirmation before running it.

## Usage

```
aksh> ls | grep .c | wc -l
aksh> echo $HOME
aksh> cd ~/Documents && pwd
aksh> echo hello > out.txt
aksh> ai show disk usage of current directory
aksh> help
```
