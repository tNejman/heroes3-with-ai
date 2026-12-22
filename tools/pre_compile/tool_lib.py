from pathlib import Path
from sys import stderr
from typing import Final, List

CPP_FILE_EXT_GLOB_PATTERNS: Final[List[str]] = ["*.h", "*.hpp", "*.cc", "*.tpp"]

def print_err(*args, **kwargs):
    print(*args, file=stderr, **kwargs)

def findPathsMatchingGlobs(search_start_path: Path, globs: List[str]) -> List[Path]:
    if len(globs) == 0:
        print_err("findPathsMatchingGlobs called with no glob")
        exit(1)

    matching_file_paths = []

    for glob in globs:
        matching_file_paths += [path for path in search_start_path.rglob(glob)]

    return matching_file_paths

def getFileLines(path: Path, newline: str | None = None) -> List[str]:
    with open(path, newline=newline) as file:
        return file.readlines()
    
def writeLinesToFile(path: Path, lines: List[str], newline: str | None = None) -> None:
    with open(path, 'w', newline=newline) as file:
        file.writelines(lines)