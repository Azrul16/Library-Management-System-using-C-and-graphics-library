# Library Management System

A desktop library catalog and circulation system written in C++ using the
WinBGIm implementation of `graphics.h`. The project demonstrates a
mouse-driven graphical interface, file persistence, catalog searching,
circulation tracking, overdue detection, and report generation without a
third-party GUI framework.

## Contents

- [Features](#features)
- [Interface](#interface)
- [Requirements](#requirements)
- [Project Structure](#project-structure)
- [Build and Run](#build-and-run)
- [Using the Application](#using-the-application)
- [Data Storage](#data-storage)
- [CSV Reports](#csv-reports)
- [VS Code Configuration](#vs-code-configuration)
- [Troubleshooting](#troubleshooting)

## Features

### Catalog Management

- Add books with ID, title, author, category, publication year, and shelf
- Edit existing book information
- Delete available books after confirmation
- Select a book directly by clicking its table row
- Display books in a paginated table

### Issue and Return

- Issue an available book to a named borrower
- Set a custom loan period from 1 to 365 days
- Automatically record issue and due dates
- Return books through a confirmation dialog
- Prevent issued books from being issued again or deleted
- Mark books as overdue when their due date has passed

### Search, Filter, and Sort

- Search by ID, title, author, borrower, category, or shelf
- Filter by all, available, issued, or overdue books
- Sort by book ID, title, or author
- Combine search terms with the active filter and sort mode

### Graphics

- Dashboard statistic cards
- Live available/issued pie chart
- Graphical action icons and book illustrations
- Color-coded status badges and alerts
- Mouse-driven buttons and table selection
- Input and confirmation dialogs
- Responsive pagination controls

### Persistence and Reports

- Save the catalog automatically in `books.dat`
- Load saved records when the application starts
- Read records created by the earlier five-column version
- Export the catalog to `library_report.csv`

## Interface

The application opens a `1360 x 768` WinBGIm window containing:

1. A header with the application title and graphical book artwork.
2. A left control panel for catalog and circulation actions.
3. Dashboard cards showing total, available, issued, and overdue counts.
4. A searchable and sortable book table.
5. Previous and next controls for navigating catalog pages.
6. A status bar that reports successful actions, validation errors, and
   cancellations.

## Requirements

This project targets Windows because WinBGIm uses Windows graphics libraries.

- Windows 10 or Windows 11
- A GCC/MinGW compiler compatible with WinBGIm
- WinBGIm `graphics.h` and `libbgi.a`
- Code::Blocks with WinBGIm, or Visual Studio Code with the C/C++ extension

The checked-in configuration expects CodeBlocks-EP at:

```text
C:\Program Files (x86)\CodeBlocks-EP
```

Its required files are expected at:

```text
MinGW\bin\g++.exe
MinGW\bin\gdb.exe
sdk\winbgim\include\graphics.h
sdk\winbgim\lib\libbgi.a
```

## Project Structure

```text
library-management/
|-- .vscode/
|   |-- c_cpp_properties.json   IntelliSense configuration
|   |-- extensions.json         Recommended VS Code extension
|   |-- launch.json             Debug configuration
|   |-- settings.json           Shared toolchain path and editor settings
|   `-- tasks.json              Debug and release build tasks
|-- library-management.cbp      Code::Blocks project
|-- project.cpp                 Application source code
|-- README.md                   Project documentation
`-- .gitignore                  Generated and local file exclusions
```

These files are generated while the application is used and are not committed:

```text
bin/                            Compiled executables
obj/                            Compiler object files
books.dat                       Local library database
library_report.csv              Exported report
```

## Build and Run

### Visual Studio Code

1. Install the recommended Microsoft C/C++ extension when VS Code prompts.
2. Open this project folder in VS Code.
3. Verify `libraryManagement.codeBlocksRoot` in `.vscode/settings.json`.
4. Press `Ctrl+Shift+B`.
5. Select **Build Library Management (Debug)**.
6. Press `F5` to start the application with the debugger.

The launch configuration runs the executable from `bin/Debug`. Therefore,
`books.dat` and `library_report.csv` are created in that directory.

To create an optimized executable, run:

```text
Terminal > Run Task > Build Library Management (Release)
```

The release executable is written to:

```text
bin\Release\library-management.exe
```

### Code::Blocks

1. Open `library-management.cbp`.
2. Confirm that the compiler is the GCC/MinGW installation bundled with
   CodeBlocks-EP.
3. Confirm these search directories in **Project build options**:

```text
Compiler: $(CODEBLOCKS)\sdk\winbgim\include
Linker:   $(CODEBLOCKS)\sdk\winbgim\lib
```

4. Select the Debug or Release target.
5. Choose **Build and run**.

### Manual MinGW Command

Run the following command from PowerShell after placing the MinGW `bin`
directory on `PATH`:

```powershell
g++ project.cpp -o bin\Debug\library-management.exe `
  -std=c++98 -Wall -Wextra -pedantic `
  -I"C:\Program Files (x86)\CodeBlocks-EP\sdk\winbgim\include" `
  -L"C:\Program Files (x86)\CodeBlocks-EP\sdk\winbgim\lib" `
  -lbgi -lgdi32 -lcomdlg32 -luuid -loleaut32 -lole32
```

## Using the Application

### Add a Book

1. Click **ADD BOOK**.
2. Enter a unique numeric ID.
3. Enter the title, author, category, publication year, and shelf.
4. Press `Enter` after each field.

The new record is saved immediately.

### Select and Edit

Click a row to select it. The selected ID is automatically inserted into
dialogs opened by **EDIT BOOK**, **ISSUE BOOK**, **RETURN BOOK**, and
**DELETE BOOK**.

When editing a field, the current value is shown. Use `Backspace` to change it,
`Enter` to confirm it, or `Esc` to cancel.

### Issue a Book

1. Select a book or enter its ID.
2. Enter the borrower's name.
3. Enter a loan period between 1 and 365 days.

The application records today's issue date and calculates the due date.

### Return or Delete

Return and delete operations show a confirmation dialog:

- Press `Y` to confirm.
- Press `N` or `Esc` to cancel.

An issued book must be returned before it can be deleted.

### Search, Filter, and Sort

- **SEARCH** applies a case-insensitive search across all catalog fields.
- **CHANGE FILTER** cycles through all, available, issued, and overdue.
- **CHANGE SORT** cycles through ID, title, and author.

The active search, filter, and sort mode are shown above the table.

## Data Storage

Each book is stored as a pipe-separated line in `books.dat`:

```text
id|title|author|issued|borrower|category|year|shelf|issueDate|dueDate
```

Example:

```text
101|The C++ Programming Language|Bjarne Stroustrup|1|A. Reader|Programming|2013|A-04|2026-06-12|2026-06-26
```

Important notes:

- The file is rewritten after every catalog or circulation change.
- The `|` character is rejected in input because it is the field separator.
- Older records containing only ID, title, author, status, and borrower are
  loaded with default category and shelf values.
- `books.dat` is local runtime data and is excluded by `.gitignore`.

## CSV Reports

Click **EXPORT CSV** to create `library_report.csv`. It contains:

- ID
- Title
- Author
- Category
- Publication year
- Shelf
- Current status
- Borrower
- Issue date
- Due date

The report can be opened in Excel, LibreOffice Calc, or another spreadsheet
application.

## VS Code Configuration

The `.vscode` directory is committed so the project can be built without
manually recreating compiler and linker arguments.

To use a different Code::Blocks installation, edit only this setting:

```json
"libraryManagement.codeBlocksRoot": "C:/your/CodeBlocks/path"
```

The IntelliSense, build, and debug configurations all derive their paths from
that value.

## Troubleshooting

### `graphics.h: No such file or directory`

Check that `graphics.h` exists under the configured
`sdk/winbgim/include` directory and update
`libraryManagement.codeBlocksRoot` if necessary.

### `cannot find -lbgi`

Check that `libbgi.a` exists under `sdk/winbgim/lib`. The linker search path
must reference that directory.

### `CreateProcess: No such file or directory`

The old MinGW compiler may be unable to locate its internal programs. Use the
included VS Code task, which temporarily adds the configured MinGW `bin`
directory to `PATH`.

### Program builds but debugging does not start

Run the Debug build task first and confirm this file exists:

```text
bin\Debug\library-management.exe
```

Also confirm that `gdb.exe` exists in the configured MinGW `bin` directory.

### Saved records seem to be missing

Data files are relative to the executable's working directory. The included
VS Code launch configuration uses `bin/Debug`, while another IDE may use a
different working directory.

## License

No license has been added to this repository. Add a license file before
redistributing the project if required.
