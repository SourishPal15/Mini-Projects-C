# Typing Speed Checker

A console typing speed test written in C for Windows. It builds a random practice passage from external word-bank files, times you with a high-resolution Windows timer, and reports speed and accuracy. Every test is saved so you can track your progress and personal best.

## Features

- Random passages of **25, 50, 100 (default) or 200 words**
- Three difficulty levels, each with its own word bank (`words/easy.txt`, `words/medium.txt`, `words/hard.txt`)
- Word banks are loaded into dynamically allocated memory, so they can hold thousands of words and be expanded without touching the source code
- Occasional punctuation and capitalization, increasing with difficulty
- Timer starts at your **first keystroke** and stops when you press Enter, measured with `QueryPerformanceCounter`
- Character-by-character comparison including spaces and punctuation
- Statistics after every test: time, characters, words, correct/incorrect characters, accuracy, gross WPM and net WPM
- Results saved to `results/results.txt` without overwriting earlier tests
- View previous results and your personal best (overall and per difficulty)
- Repeat tests straight away
- Input validation and graceful handling of missing, empty or malformed files

## Requirements

- Windows 7 or later
- GCC through MinGW or MinGW-w64 (for example via MSYS2)
- No external libraries

## Project Structure

```
Typing-Speed-Checker/
├── main.c              Main menu and program loop
├── typing_test.c/.h    Passage generation, input capture and test flow
├── file_handler.c/.h   Word bank loading and results storage
├── statistics.c/.h     Timer and typing statistics
├── words/
│   ├── easy.txt
│   ├── medium.txt
│   └── hard.txt
├── results/
│   └── results.txt
└── README.md
```

## Compilation

Open a terminal in the project folder and run:

```
gcc -Wall -Wextra -O2 main.c typing_test.c file_handler.c statistics.c -o typing_speed_checker.exe
```

## Running

Always launch the program from the project folder, because the word banks and results file are located through relative paths:

```
typing_speed_checker.exe
```

## How to Use

1. Choose **Select Difficulty** to pick Easy, Medium or Hard and a passage length. The default is Medium with 100 words.
2. Choose **Start Typing Test**. The passage is displayed.
3. Read it, then press **Enter** when you are ready.
4. Type the passage exactly as shown. The timer starts with your first key press.
5. Press **Backspace** to fix mistakes, **Enter** to submit, or **Esc** to cancel the test (nothing is saved).
6. Review your results, then choose whether to take another test.

## How Scores Are Calculated

```
Gross WPM = Total Characters Typed / (5 x Time in Minutes)
Accuracy  = (Correct Characters / Total Characters Typed) x 100
Net WPM   = Gross WPM x (Accuracy / 100)
```

Gross WPM is your raw speed. Net WPM adjusts it for mistakes and is the number used for your personal best. Characters are compared position by position against the passage, so a single missed or extra character shifts every character after it. Submitting early lowers your total but not your accuracy, so the results screen also shows how much of the passage you completed.

## Customizing the Word Banks

Each file in `words/` holds one word per line. To expand a bank, open the file in any text editor and add more words, then save it. No recompilation is needed.

- Words may contain letters, apostrophes and hyphens, up to 24 characters
- Empty lines and invalid entries are ignored
- Each file needs at least 10 valid words
- Repeated words in the file are allowed and simply become more likely to be picked

## Results File Format

`results/results.txt` stores one test per line:

```
Date and Time|Difficulty|Words|Time (s)|Gross WPM|Net WPM|Accuracy
2026-12-01 14:30:05|Medium|100|92.41|48.30|46.12|95.48
```

If the file is missing it is created on the first saved test. Lines that cannot be read are skipped. You can delete the file to reset your history.

## Notes

- Backspace works correctly across wrapped console lines.
- Input beyond twice the passage length is ignored.
- The program contains no comments in its source code by design.
