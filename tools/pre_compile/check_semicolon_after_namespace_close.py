from pathlib import Path
import sys
from typing import Final, List
import re

from tools.pre_compile.tool_lib import CPP_FILE_EXT_GLOB_PATTERNS, findPathsMatchingGlobs, getFileLines, print_err, writeLinesToFile

def removeSemicolonFromNamespaceEndLine(file_lines: List[str]) -> List[str]:
    RULE: Final[re.Pattern] = re.compile(r"}; *// namespace.*")
    
    cleaned_lines: List[str] = []
    
    for line in file_lines:
        matches: List[str] = RULE.findall(line)
        # assert(len(matches) == 0 or len(matches) == 1)
        match len(matches):
            case 0:
                cleaned_lines.append(line)
            case 1:
                cleaned_lines.append(line.replace(';', ''))
            case 2:
                # yes that's an error
                print_err("more than two namespaces ended in the same line")
                sys.exit(1)
    
    return cleaned_lines

def main() -> int:
    CWD: Final[Path] = Path.cwd()
    FILE_LOCATIONS: Final[List[str]] = ["aux", "core", "engine"]
    
    file_paths: List[Path] = []
    
    for file_loc in FILE_LOCATIONS:
        file_paths += findPathsMatchingGlobs(CWD/file_loc, CPP_FILE_EXT_GLOB_PATTERNS)
        
    for file_path in file_paths:
        lines = getFileLines(file_path, newline='')
        cleaned_lines = removeSemicolonFromNamespaceEndLine(lines)
        if lines != cleaned_lines:
            writeLinesToFile(file_path, cleaned_lines, newline='')
    
    return 0

if __name__ == "__main__":
    main()