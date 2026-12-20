# ToDo-ist

A small command-line to-do list where tasks can have subtasks, and those subtasks can have subtasks, and so on, for as long as your procrastination allows.

Every task lives in a tree. Finish all the children of a task and the parent notices and completes itself. Move around the tree like folders in a terminal, link tasks to each other, and always know where you are.

```
root
└── garden
    ├── buy-seeds        (done)
    └── dig-beds
```

## Installing

### Windows

Download `ToDo-ist-0.1-alphapancake-setup.exe` from the [Releases page](https://github.com/Oleks0ir/ToDo-ist/releases) and run it. No admin rights needed. The wizard:

- installs `todoist.exe` for your user account
- offers to add it to your PATH (say yes, and `todoist` works in any terminal)
- creates an empty task list in `C:\Users\<you>\.todoist`

Open a **new** terminal afterwards and type `todoist -h`. To uninstall, use *Settings → Apps*. Your tasks stay where they are, just in case.

### Linux

You need a C++17 compiler, CMake 3.23+ and git (on Ubuntu/Debian: `sudo apt install build-essential cmake git`). Then, from the project folder:

```sh
./install.sh
```

The script asks where to install (default `~/.local/bin`), builds ToDo-ist, installs it and creates an empty task list in `~/.todoist`.

### Building it yourself

ToDo-ist uses [nlohmann/json](https://github.com/nlohmann/json). If a copy is in `lib/json`, the build uses it. If not, CMake downloads version 3.11.3 for you on the first configure.

```sh
cmake -S . -B build -G Ninja
cmake --build build
```

This produces `build/todoist` (or `build/todoist.exe` on Windows).

To build the Windows installer, make a release build into `build-release`, then compile `installer/todoist.iss` with [Inno Setup 6](https://jrsoftware.org/isinfo.php). The result lands in `dist/`.

## Where your tasks live

Your tasks are kept in a `.todoist` folder:

```
.todoist/
├── config.json        settings and your current position
└── jobs/
    ├── default.json   the tasks of the "default" job
    └── ...            one file per job
```

ToDo-ist looks for it in two places, in this order:

1. the folder you're running it from, so a project can have its own private list
2. your home folder: `C:\Users\<you>\.todoist` on Windows, `~/.todoist` on Linux

The installers set up the second one for you. Starter files to copy by hand are in `installer/data/`.

## Concepts

**Job.** A whole to-do list with its own task tree, stored in one file under `.todoist/jobs/`. You start with a job called `default`, and `^N` creates more.

**Task.** A named item with notes and a state: `p` (in progress) or `c` (complete). Names can't contain spaces, so use `dashes-instead`.

**The tree.** Every task has exactly one parent. At the top sits `root`, which can't be deleted. A task's counters, shown as `[done/total]`, count everything below it: children, grandchildren and so on. When all of them are done, the task completes itself and tells its own parent.

**Current position.** Like a working directory in a terminal. Some commands act on "the current task" when you don't name one. `-m` moves you around and `-w` tells you where you are.

**`-p`, the previous task.** Most commands accept `-p` in place of a task name. It means "the last task I created", for when you can't remember the name you typed five seconds ago.

## Commands

Run `todoist` with no arguments for a greeting, or `todoist -h` for the built-in help.

| Command | What it does |
| --- | --- |
| `-n [name] [parent]` | Create a task. With no name, it gets one from the clock, like `Task-2026-12-20-19:24:00`. With a parent, it goes under that task; otherwise under `root`. |
| `-c [name]` | Mark a task complete. With no name, completes the current task. If it still has unfinished children, you're asked to confirm. |
| `-d [name]` | Delete a task. With no name, deletes the current task after asking. If it has children, you choose: `Y` delete them all, `R` hand them to the task's parent, or `N` cancel. |
| `-e name -n` | Rename a task. Its children follow it. |
| `-e name -d` | Edit a task's notes. |
| `-l child... parent` | Move one or more tasks under a new parent. |
| `-m name` | Make a task your current position. |
| `-r [name]` | Show a task: state, counters, where it sits in the tree, its parent and notes. With no name, shows the current task. |
| `-s name` | Print a task's full address, like `<default>root/garden/dig-beds`. |
| `-s name -r` | Print a task's address relative to your current position, like `../dig-beds`. |
| `-w` | Where am I? Prints your current position. |
| `^N` | Create a new job. You're asked for its name, and then you're switched into it, standing at its `root`. In Windows `cmd`, `^` is a special character, so type `todoist "^N"` there. |

### A short session

```sh
todoist -n garden                      # a new task under root
todoist -n buy-seeds                   # two more...
todoist -n dig-beds
todoist -l buy-seeds dig-beds garden   # ...moved under garden
todoist -m garden                      # step into garden
todoist -w                             # <default>root/garden/
todoist -c buy-seeds                   # one down
todoist -s dig-beds -r                 # <default>dig-beds
todoist -s garden                      # <default>root/garden
todoist -r garden                      # Status: p [1/2]
```

## Status and roadmap

ToDo-ist is young, and some corners are still under construction:

- `-f` (a full explanation of each command) isn't implemented yet.
- `-m` with no task name ("step one level back") isn't implemented yet; for now, name the task you want to go to.
- `-r name -m` (read a task and move to it) isn't implemented yet.
- There's no command yet to switch back to an earlier job. For now, change `currentJob` in `.todoist/config.json`.
- `^O` (interactive settings) isn't available yet. Edit `.todoist/config.json` by hand.
- A task can only have one parent. Several parents are planned.
- Flags are parsed per command. A single flag parser for all commands is planned.
- After a task is deleted, `-p` can still point at it.

## License

ToDo-ist is released under the MIT License. See [LICENSE](LICENSE).

It uses [nlohmann/json](https://github.com/nlohmann/json), which is also MIT-licensed.
