# Library Management System

A graphical C++ library management application built with the WinBGIm
implementation of `graphics.h`.

## Features

- Add and permanently store books
- Issue books to borrowers
- Return issued books
- Search by ID, title, author, or borrower
- Delete available books
- Paginated book table and collection statistics

Records are saved automatically in `books.dat` beside the executable.

## Build with Code::Blocks

1. Open `library-management.cbp`.
2. Make sure Code::Blocks includes WinBGIm under `sdk/winbgim`.
3. Select **Build and run**.

The project already links these required libraries:

```text
bgi
gdi32
comdlg32
uuid
oleaut32
ole32
```

If WinBGIm is installed elsewhere, update the compiler and linker search paths
in the Code::Blocks project settings.
