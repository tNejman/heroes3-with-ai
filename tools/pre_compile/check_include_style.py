

from pathlib import Path
import sys
from typing import Final, Iterable, List, Tuple
from sys import stderr
import re
from enum import Enum
import difflib

BOLD_GREEN_MARKER: Final[str] = "\033[1;32m"
CLEAR_MARKER: Final[str] = "\033[0m"
FILE_SECTIONS: Final[List[str]] = ["aux", "engine/model", "core", "engine/platform"]
LABEL_WIDTH: Final[int] = max(len(f"{section} files") for section in FILE_SECTIONS)

class RequestedSyle(Enum):
    QUOTATIONS = 0
    ANGLE_BRACKETS = 1
    
class LineDiff:
    def __init__(self, line_num: int, line1: str, line2: str) -> None:
        self.line_num = line_num
        self.line1 = line1
        self.line2 = line2

    def __str__(self) -> str:
        old = self.line1.rstrip('\n')
        new = self.line2.rstrip('\n')
        old_parts = ['-']
        new_parts = ['+']
        for tag, old_start, old_end, new_start, new_end in difflib.SequenceMatcher(None, old, new).get_opcodes():
            if tag == 'equal':
                old_parts.append(old[old_start:old_end])
                new_parts.append(new[new_start:new_end])
                continue
            old_parts.append(f'\033[1;31m{old[old_start:old_end]}\033[0m')
            new_parts.append(f'\033[1;32m{new[new_start:new_end]}\033[0m')
        return ''.join(old_parts) + '\n' + ''.join(new_parts) + '\n'

    def __repr__(self) -> str:
        return self.__str__()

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

def checkFileIncludes(paths: List[Path], banned_includes: List[str], note: str = "") -> bool:
    retv = True
    
    if len(paths) == 0 or len(banned_includes) == 0:
        return True
    
    for path in paths:
        with open(path) as file:
            for line_num, line in enumerate(file, start=1):
                for banned_include in banned_includes:
                    if line.startswith(banned_include):
                        print_err(f"file ${path} contains banned include: ${line_num}:${line.rstrip('\n')}", end='')
                        if note:
                            print_err(f"; note: ${note}")
                        else:
                            print_err()
                        retv = False
             
    return retv

def getFileLines(path: Path) -> List[str]:
    lines = []
    with open(path) as file:
        for line in file:
            lines.append(line)
            
    return lines

def changeIncludeStyleToQuotations(line: str) -> str:
    if '<' not in line or '>' not in line:
        print_err("changeIncludeStyleToQuotations got a line without angled brackets")
        exit(1)
    
    return line.replace('<', '"').replace('>', '"')

def changeIncludeStyleToAngleBrackets(line: str) -> str:
    if line.count('"') != 2:
        print_err("changeIncludeStyleToAngleBrackets got a line without quotations")
    
    return line.replace('"', '>').replace('>', '<', 1)


def changeIncludeStyle(line: str, requested_style: RequestedSyle) -> str:
    # line is either:
    #   #include <abc/def>
    #   #include "abc/def"
    
    if not line.startswith("#include "):
        print_err("not include line passed to changeIncludeStyle: " + line)
        exit(1)
    
    match requested_style:
        case RequestedSyle.ANGLE_BRACKETS:
            return changeIncludeStyleToAngleBrackets(line)
        case RequestedSyle.QUOTATIONS:
            return changeIncludeStyleToQuotations(line)
        case _:
            print_err("unknown requested style")
            exit(1)

def fixIncludeStyle(lines: List[str], pattern: re.Pattern, requested_style: RequestedSyle) -> List[str]:
    fixed_lines = []
    
    for line in lines:
        matches = pattern.findall(line)
        
        match len(matches):
            case 0:
                fixed_lines.append(line)
                continue
            case 1:
                fixed_lines.append(changeIncludeStyle(line, requested_style))
            case _:
                print_err("found more than one include in line: " + line)
                exit(1)
    
    return fixed_lines

def getDiffsBetweenLineLists(lines1: List[str], lines2: List[str]) -> List[LineDiff]:
    if len(lines1) != len(lines2):
        print_err(f"getDiffsBetweenLineLists got lists of differing lengths: {len(lines1)} vs {len(lines2)}")
    
    differing_lines = []
    
    line_num = 1
    for line1, line2 in zip(lines1, lines2):
        if line1 != line2:
            differing_lines.append(LineDiff(line_num, line1, line2))
            
        line_num += 1
    
    return differing_lines

def suggestIncludeStyleChanges(paths: List[Path], patterns_and_req_styles: List[Tuple[re.Pattern, RequestedSyle]]) -> List[Tuple[Path, List[LineDiff]]]:
    suggested_changes = []
    
    for path in paths:
        lines = getFileLines(path)
        fixed_lines = lines
        for pattern, style in patterns_and_req_styles:
            fixed_lines = fixIncludeStyle(fixed_lines, pattern, style)

        diffs = getDiffsBetweenLineLists(lines, fixed_lines)
        if len(diffs) > 0:
            suggested_changes.append((path, diffs))
        
    return suggested_changes

def applyDiffsToLines(lines: List[str], diffs: List[LineDiff]) -> List[str]:
    fixed_lines = []
    
    for line_num, line in enumerate(lines, start=1):
        maybe_diff = next(filter(lambda line_diff: line_diff.line_num == line_num, diffs), None)
        if maybe_diff == None:
            fixed_lines.append(line)
        else:
            fixed_lines.append(maybe_diff.line2)
    
    return fixed_lines

def applyDiffsToFile(path: Path, diffs: List[LineDiff]) -> None:
    fixed_lines = applyDiffsToLines(getFileLines(path), diffs)
    with open(path, "w") as file:
        file.writelines(fixed_lines)

def applyDiffs(diff_info:Iterable[Tuple[Path, List[LineDiff]]]) -> None:
    for path, diffs in diff_info:
        applyDiffsToFile(path, diffs)

def applyDiffsSep(paths: List[Path], all_diffs: List[List[LineDiff]]) -> None:
    if len(paths) != len(all_diffs):
        print_err(f"applyDiffsSep got differing length paths and diffs: {len(paths)} vs {len(all_diffs)}")
        
    applyDiffs(zip(paths, all_diffs))

def makeRegexPattern(base: str, end: str) -> re.Pattern:
    return re.compile(base + end)

def makeRegexPatternEndingQuotation(base: str) -> re.Pattern:
    return makeRegexPattern(base, r'.*"')

def makeRegexPatternEndingAngleBracket(base: str) -> re.Pattern:
    return makeRegexPattern(base, r'.*>')

def convertBaseIncludesToRegexPatterns(base_includes: List[str]) -> List[re.Pattern]:
    patterns = []
    
    for base_include in base_includes:
        if '"' in base_include:
            patterns.append(makeRegexPatternEndingQuotation(base_include))
        elif '<' in base_include:
            patterns.append(makeRegexPatternEndingAngleBracket(base_include))
        else:
            print_err("unknown base include: " + base_include)
            exit(1)
    
    return patterns

def convertBaseIncludesToRegexPatternsAndAddRequestedChange(base_includes: List[str]) -> List[Tuple[re.Pattern, RequestedSyle]]:
    patterns_and_changes = []
    
    for base_include in base_includes:
        if '"' in base_include:
            patterns_and_changes.append((makeRegexPatternEndingQuotation(base_include), RequestedSyle.ANGLE_BRACKETS))
        elif '<' in base_include:
            patterns_and_changes.append((makeRegexPatternEndingAngleBracket(base_include), RequestedSyle.QUOTATIONS))
        else:
            print_err("unknown base include: " + base_include)
            exit(1)
    
    return patterns_and_changes

def checkFileIncludesAndSuggestIncludeStyleChanges(file_paths: List[Path], banned_includes: List[str], wrong_style_includes: List[str], file_section: str) -> bool:
    if len(file_paths) == 0:
        print_err("checkFileIncludesAndSuggestIncludeStyleChanges got 0 file paths")
        sys.exit(1)
        
    ok = checkFileIncludes(file_paths, banned_includes)
    suggested_changes = suggestIncludeStyleChanges(file_paths, convertBaseIncludesToRegexPatternsAndAddRequestedChange(wrong_style_includes))
    if len(suggested_changes) != 0:
        for path, diffs in suggested_changes:
            print(path, *diffs, sep='\n')
        user_input = input("apply suggested changes? [Y/n]")
        if user_input == 'y' or user_input == 'Y' or user_input == '':
            applyDiffs(suggested_changes)
        else:
            ok = False
    else:
        label = f"{file_section} files"
        print(f"        - {label:.<{LABEL_WIDTH}}..{BOLD_GREEN_MARKER}OK{CLEAR_MARKER}")
        
    return ok

def main() -> int:
    CPP_FILE_EXT_GLOB_PATTERNS: Final[List[str]] = ["*.h", "*.hpp", "*.cc", "*.tpp"]
    CWD: Final[Path] = Path.cwd()
    INCLUDE_ENGINE_QUOTATION: Final[str] = r'#include "engine'
    INCLUDE_ENGINE_ANGLE_BRACKET: Final[str] = r"#include <engine"

    INCLUDE_AUX_QUOTATION: Final[str] = r'#include "aux'
    INCLUDE_AUX_ANGLE_BRACKET: Final[str] = r"#include <aux"

    INCLUDE_ENGINE_MODEL_QUOTATION: Final[str] = r'#include "engine/model'
    INCLUDE_ENGINE_MODEL_ANGLE_BRACKET: Final[str] = r"#include <engine/model"
        
    INCLUDE_ENGINE_PLATFORM_QUOTATION: Final[str] = r'#include "engine/platform'
    INCLUDE_ENGINE_PLATFORM_ANGLE_BRACKET: Final[str] = r"#include <engine/platform"
    
    INCLUDE_CORE_QUOTATION: Final[str] = r'#include "core'
    INCLUDE_CORE_ANGLE_BRACKET: Final[str] = r"#include <core"
    
    INCLUDE_CORE_ANY: Final[List[str]] = [INCLUDE_CORE_QUOTATION, INCLUDE_CORE_ANGLE_BRACKET]
    INCLUDE_ENGINE_ANY: Final[List[str]] = [INCLUDE_ENGINE_QUOTATION, INCLUDE_ENGINE_ANGLE_BRACKET]
    INCLUDE_ENGINE_PLATFORM_ANY: Final[List[str]] = [INCLUDE_ENGINE_PLATFORM_QUOTATION, INCLUDE_ENGINE_PLATFORM_ANGLE_BRACKET]
    
    correct = True
    
    ### 1.1. aux mustn't include anything from others
    ### 1.2. aux must include aux with quotation marks
    aux_file_paths = findPathsMatchingGlobs(CWD/"aux", CPP_FILE_EXT_GLOB_PATTERNS)
    aux_banned_includes = INCLUDE_CORE_ANY + INCLUDE_ENGINE_ANY
    aux_wrong_style_includes = [INCLUDE_AUX_ANGLE_BRACKET]
    correct &= checkFileIncludesAndSuggestIncludeStyleChanges(file_paths=aux_file_paths, 
                                                              banned_includes=aux_banned_includes, 
                                                              wrong_style_includes=aux_wrong_style_includes,
                                                              file_section="aux")
    
    # ### 2.1. engine/model mustn't include engine/platform or core
    # ### 2.2. engine/model must include engine/model with quotation marks
    ### 2.3. engine/model must include aux with angled brackets
    engine_model_file_paths = findPathsMatchingGlobs(CWD/"engine/model", CPP_FILE_EXT_GLOB_PATTERNS)
    engine_model_banned_includes = INCLUDE_CORE_ANY + INCLUDE_ENGINE_PLATFORM_ANY
    engine_model_wrong_style_includes = [INCLUDE_ENGINE_MODEL_ANGLE_BRACKET, INCLUDE_AUX_QUOTATION]
    correct &= checkFileIncludesAndSuggestIncludeStyleChanges(file_paths=engine_model_file_paths, 
                                                              banned_includes=engine_model_banned_includes, 
                                                              wrong_style_includes=engine_model_wrong_style_includes,
                                                              file_section="engine/model")
    
    # ### 3.1. core mustn't include engine/platform
    # ### 3.2. core must include aux, engine/model with angled brackets
    # ### 3.3. core must include core with quotations
    core_file_paths = findPathsMatchingGlobs(CWD/"core", CPP_FILE_EXT_GLOB_PATTERNS)
    core_banned_includes = INCLUDE_ENGINE_PLATFORM_ANY
    core_wrong_style_includes = [INCLUDE_ENGINE_MODEL_QUOTATION, INCLUDE_AUX_QUOTATION, INCLUDE_CORE_ANGLE_BRACKET]
    correct &= checkFileIncludesAndSuggestIncludeStyleChanges(file_paths=core_file_paths, 
                                                              banned_includes=core_banned_includes, 
                                                              wrong_style_includes=core_wrong_style_includes,
                                                              file_section="core")
        
    
    # ### 4.1. engine/platform must include aux, engine/mode, core, engine/platform with angled brackets
    engine_platform_file_paths = findPathsMatchingGlobs(CWD/"engine/platform", CPP_FILE_EXT_GLOB_PATTERNS)
    engine_platform_banned_includes: List[str] = []
    engine_platform_wrong_style_includes = [INCLUDE_AUX_QUOTATION, INCLUDE_ENGINE_MODEL_QUOTATION, INCLUDE_CORE_QUOTATION, INCLUDE_ENGINE_PLATFORM_QUOTATION]
    correct &= checkFileIncludesAndSuggestIncludeStyleChanges(file_paths=engine_platform_file_paths, 
                                                              banned_includes=engine_platform_banned_includes, 
                                                              wrong_style_includes=engine_platform_wrong_style_includes,
                                                              file_section="engine/platform")
        
    
    if not correct:
        sys.exit(1)
    
    return 0

if __name__ == "__main__":
    main()