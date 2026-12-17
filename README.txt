Object-Oriented Programming and Software Engineering - Exercise 4

Authors
Elyasaf Tsubara
Netanel Markovsky

Overview
A graphical editor for one Digger level. The top toolbar selects player,
monster, diamond, wall, stone or gift. The selected tool remains active until
another is chosen. ERASE deletes cells, and the blank-page button asks for dimensions in
the console before reopening a blank board. SAVE writes Board.txt. Right
click also erases a cell. Escape or the window close button exits.

Files created
include/Board.h, src/Board.cpp: board symbols, player position and file I/O.
include/BoardInput.h, src/BoardInput.cpp: validated console input for dimensions.
include/Button.h, src/Button.cpp: individual toolbar click and drawing behavior.
include/GameObject.h, src/GameObject.cpp: drawing from the sprite atlas.
include/Editor.h, src/Editor.cpp: window, layout, events and toolbar setup.
src/main.cpp: load saved board or prompt for a new board and run the editor.
resources/digger_sprites.png: six transparent game illustrations.
resources/DejaVuSans.ttf, FONT_LICENSE.txt: font and its license.
README.txt: this file.
The CMake files came from the starter project. The top-level CMakeLists.txt
contains the authors and retains the course SFML 3.1 setup on Windows.

Main data structures
Board stores vector<string> with one string per row and optional<pair<int,int>>
for the player's cell. Editor owns one Font and one Texture, reused by drawing.
A vector<Button> contains each button and its own click action.

Algorithms
Mouse coordinates are translated into a board row and column by subtracting
the grid origin and dividing by the tile size. Moving the player clears its old
cell before inserting it at the new cell. Image selection finds the symbol in
"/!D#@+" and picks one of six 512x512 sections of a 1536x1024 image. The same
font and texture are loaded only once. Layout scales the grid to the desktop.

Design
Board owns cell content, player uniqueness and file I/O, without SFML.
Button draws itself and invokes its action when clicked. GameObject stores only
a symbol; its draw function creates an SFML Sprite locally from the shared
texture. Editor owns graphic resources, the window and event routing. No game
object owns a drawable SFML object. No inheritance was needed because objects
have the same editor behavior and differ only by their symbol and picture.

Board.txt format
First line: ROWS COLUMNS (two positive integers, each at most 100).
Then exactly ROWS lines, each exactly COLUMNS characters long, preserving
spaces at the end of lines. Characters: '/' player, '!' monster, 'D' diamond,
'#' wall, '@' stone, '+' gift, ' ' empty. Example:
3 5
#####
#/D+#
#####
Only one level is stored. Board.txt is beside the executable,
not resources. It is created beside the executable by SAVE and loaded at startup if it
exists. This rectangular format is documented here and differs from exercise
2's square-board header with a stone allowance.

Other notes
Placing the player somewhere else clears the previous player. Clicking an
occupied cell with another tool replaces it. SAVE is disabled until the board
contains a player; a rejected save leaves the existing Board.txt unchanged.
NEW BOARD does not overwrite the disk file until SAVE is clicked. The editor
accepts 1-100 rows and columns; very large boards become small on screen.
Reachability of diamonds is the level creator's responsibility. The font and
sprite image are both included in resources and copied alongside the build.

Optional play mode
PLAY uses the current board without saving or modifying it. Arrow keys move
one cell and Space advances a turn without moving. Escape returns to the
editor. The original exercise 2 movement, monster rules, three lives, and
scoring are reused for the editor's single rectangular stage. Since this
file format has no stone quota, the number of stones on the board is used.
The Digger opens gifts by stepping on them. A box awards 20 or 50 points,
one or two lives, or is empty. The result is shown above the board.
include/digger/ and src/digger/: play snapshot and original game mechanics.
The private course submission includes the required student details; this
public source tree intentionally omits student IDs.

Known bugs
