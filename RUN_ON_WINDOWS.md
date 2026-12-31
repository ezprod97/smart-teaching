# Running the project on Windows

The project was developed and tested on macOS. The code supports Windows, but these steps have not been tested on a Windows computer yet.

## 1. What you need

| Needed | Notes |
|---|---|
| Windows 10 or 11 | 64-bit |
| [Visual Studio](https://visualstudio.microsoft.com/downloads/) (Community is free), 2019 or later | In the installer, tick **Desktop development with C++**. It includes the compiler and CMake. |
| A web browser | Edge, Chrome or Firefox |

Node.js is **not** needed: the built web pages are already in `web/dist`. Internet is only needed to download Visual Studio and the project.

## 2. Download the project

1. Open <https://github.com/ezprod97/smart-teaching>.
2. Click **Code → Download ZIP**.
3. Right-click the ZIP and choose **Extract All**. Do not run the project from inside the ZIP.
   A short folder such as `C:\smart-teaching` is best.

## 3. Build

1. In the Start menu, open **Developer PowerShell for VS** (it is installed with Visual Studio).
2. Go to the project folder, the one that contains `CMakeLists.txt`:

   ```powershell
   cd C:\smart-teaching\smart-teaching-main
   ```

3. Build:

   ```powershell
   cmake -S . -B build
   cmake --build build --config Release
   ```

The programs are created in `build\Release\`.

## 4. Run the web version

Stay in the project folder and run:

```powershell
chcp 65001
.\build\Release\smart_teaching.exe --serve
```

`chcp 65001` makes the window show Chinese correctly.

Open <http://localhost:8088> in the browser. Keep the PowerShell window open while using the program, and press **Ctrl+C** in it to stop.

| Role | Account | Password |
|---|---|---|
| Admin 管理员 | `admin` | `123456` |
| Teacher 教师 | `T007` | `123456` |
| Student 学生 | `25120008` | `123456` |

The button at the top right switches between Chinese and English.

## 5. Other commands

```powershell
.\build\Release\smart_teaching.exe            # terminal menu (Chinese)
.\build\Release\smart_teaching.exe --demo     # shows every feature once
.\build\Release\smart_teaching.exe --bench    # sorting and searching performance
.\build\Release\smart_teaching.exe --reset    # creates the sample data again (all changes are lost)
.\build\Release\unit_tests.exe                # should end with "502 checks, 0 failures"
```

Do not use the terminal menu and the web version at the same time: they save to the same `data` folder.

## 6. If something goes wrong

| Problem | Solution |
|---|---|
| `cmake` is not recognized | Use **Developer PowerShell for VS**, not the normal PowerShell. Check that **Desktop development with C++** is installed. |
| CMake finds no compiler, or no `CMakeLists.txt` | Install **Desktop development with C++**; make sure you are in the folder that contains `CMakeLists.txt`. |
| `smart_teaching.exe` is not found | Look in `build\` instead of `build\Release\`: some build tools put it there. |
| The browser says "Web front end not built" | Start the program from the project folder, not from inside `build\Release`. |
| "端口 8088 被占用" (port in use) | Add another port: `--serve --port 8090`, then open <http://localhost:8090>. |
| Chinese text looks broken in the window | Run `chcp 65001` first, or use Windows Terminal. The web pages are not affected. |
| The browser cannot connect | Check that the PowerShell window is still open and shows `http://localhost:8088`. |
| Windows shows a security warning | The program is not signed. Allow it if you built it yourself from this project. It only accepts connections from the same computer. |
