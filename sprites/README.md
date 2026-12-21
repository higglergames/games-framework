# Sprites

The framework packs every `.png` in this folder and its subfolders into one sprite atlas when it starts. Each
image becomes a sprite named by its path here without `.png`, such as `icons/heart`. The atlas is cached as
`sprites.png` and `sprites.txt` in `%LOCALAPPDATA%\Games Framework\cache`, and packed again only when an image here
is added, removed, renamed or changed.

The images here are placeholders for the demo in the corner of the window.
