# ==============================================================================
# Sync lib-export Script - CMake Cross-Platform
# ==============================================================================
# Aligns the `lib-export` branch (history of mylib/ only) with `main`, following
# the workflow documented in GIT_WORKFLOW.md (sections 3 and 5):
#   0. fetch origin main + lib-export (first run: lib-export missing on the remote
#      -> BOOTSTRAP mode, the branch is created by the split and pushed with -DPUSH=ON)
#   A. merge hotfixes committed on origin/lib-export into main (if any)
#   B. git subtree split --prefix=mylib --rejoin --branch lib-export
#   C. verify: lib-export fast-forwards origin/lib-export, same tree as main:mylib
#   D. push main and lib-export (only with -DPUSH=ON, never forced)
#
# Usage: cmake [options] -P sync-lib-export.cmake
#
# Options (set via -D BEFORE -P):
#   -DPUSH=ON      Push main and lib-export after a successful verification
#   -DDRY_RUN=ON   Only run the preliminary checks, change nothing
#   -DREMOTE=<r>   Remote name (default: origin)
#   -DHELP=ON      Show this help message
#
# Run it from a library derived from the template (lib-export is optional and
# created on demand; it does not exist in the template itself), on `main`, with a
# clean working tree.
# ==============================================================================

cmake_minimum_required(VERSION 3.16)

if(DEFINED HELP)
    message("")
    message("USAGE:")
    message("  cmake [options] -P sync-lib-export.cmake")
    message("")
    message("OPTIONS:")
    message("  -DPUSH=ON      Push main and lib-export after a successful verification")
    message("  -DDRY_RUN=ON   Only run the preliminary checks, change nothing")
    message("  -DREMOTE=<r>   Remote name (default: origin)")
    message("  -DHELP=ON      Show this help message")
    message("")
    message("EXAMPLES:")
    message("  cmake -DDRY_RUN=ON -P sync-lib-export.cmake   # Preview")
    message("  cmake -P sync-lib-export.cmake                # Align locally, verify")
    message("  cmake -DPUSH=ON -P sync-lib-export.cmake      # Align, verify and push")
    message("")
    message("See GIT_WORKFLOW.md for details. Never force-push lib-export.")
    message("")
    return()
endif()

if(NOT DEFINED REMOTE)
    set(REMOTE "origin")
endif()

set(REPO_DIR "${CMAKE_CURRENT_LIST_DIR}")

# Runs git; stops with an error unless ALLOW_FAIL is given. Output goes to <out_var> (trimmed).
function(run_git OUT_VAR)
    cmake_parse_arguments(ARG "ALLOW_FAIL;QUIET" "RESULT_VAR;ERR_VAR" "" ${ARGN})
    execute_process(
        COMMAND git ${ARG_UNPARSED_ARGUMENTS}
        WORKING_DIRECTORY ${REPO_DIR}
        RESULT_VARIABLE RESULT
        OUTPUT_VARIABLE OUTPUT
        ERROR_VARIABLE ERROR_OUTPUT
        OUTPUT_STRIP_TRAILING_WHITESPACE
        ERROR_STRIP_TRAILING_WHITESPACE
    )
    if(NOT ARG_ALLOW_FAIL AND NOT RESULT EQUAL 0)
        string(REPLACE ";" " " CMD_TEXT "${ARG_UNPARSED_ARGUMENTS}")
        message(FATAL_ERROR "\n[ERROR] git ${CMD_TEXT} failed (${RESULT}):\n${ERROR_OUTPUT}\n${OUTPUT}\n")
    endif()
    if(ARG_RESULT_VAR)
        set(${ARG_RESULT_VAR} "${RESULT}" PARENT_SCOPE)
    endif()
    if(ARG_ERR_VAR)
        set(${ARG_ERR_VAR} "${ERROR_OUTPUT}\n${OUTPUT}" PARENT_SCOPE)
    endif()
    set(${OUT_VAR} "${OUTPUT}" PARENT_SCOPE)
endfunction()

message("")
message("========================================")
message("  Sync lib-export with main")
message("========================================")
message("")

# ==============================================================================
# Preliminary checks
# ==============================================================================
message("[CHECK] Repository state...")

# The template itself has no lib-export (it is created in the libraries derived from it)
run_git(ORIGIN_URL remote get-url ${REMOTE} ALLOW_FAIL)
if(ORIGIN_URL MATCHES "unit.?test.?template" AND NOT DEFINED ALLOW_TEMPLATE)
    message(FATAL_ERROR
        "\n[ERROR] This looks like the template repository itself (${ORIGIN_URL}).\n"
        "lib-export is created and kept only in libraries derived from the template.\n"
        "(Use -DALLOW_TEMPLATE=ON only if you really want it here.)\n")
endif()

run_git(CURRENT_BRANCH rev-parse --abbrev-ref HEAD)
if(NOT CURRENT_BRANCH STREQUAL "main")
    message(FATAL_ERROR "[ERROR] You must be on 'main' (current: ${CURRENT_BRANCH}).")
endif()

run_git(DIRTY status --porcelain)
if(DIRTY)
    message(FATAL_ERROR "[ERROR] Working tree is not clean. Commit or stash first (subtree split only sees commits):\n${DIRTY}")
endif()

message("[FETCH] ${REMOTE} main...")
run_git(_ fetch ${REMOTE} main)

# First export: lib-export does not exist on the remote yet
run_git(_ ls-remote --exit-code --heads ${REMOTE} lib-export ALLOW_FAIL RESULT_VAR LS_RESULT)
run_git(_ rev-parse --verify --quiet refs/heads/lib-export ALLOW_FAIL RESULT_VAR LOCAL_LIB_RESULT)
if(LS_RESULT EQUAL 0)
    set(BOOTSTRAP OFF)
    message("[FETCH] ${REMOTE} lib-export...")
    run_git(_ fetch ${REMOTE} lib-export)

    # A branch that exists but shares no history with main (e.g. created by GitHub's
    # "Include all branches" when generating a repository from a template) cannot be merged.
    run_git(_ merge-base main ${REMOTE}/lib-export ALLOW_FAIL RESULT_VAR UNRELATED_RESULT)
    if(NOT UNRELATED_RESULT EQUAL 0)
        message(FATAL_ERROR
            "\n[ERROR] ${REMOTE}/lib-export shares no history with main (unrelated histories).\n"
            "It was probably created by GitHub's \"Include all branches\" or by hand, not by 'git subtree split'.\n"
            "If nobody uses it yet, delete it and re-run this script (it will bootstrap a proper one):\n"
            "  git push ${REMOTE} --delete lib-export\n"
            "  git branch -D lib-export        (only if a local copy exists)\n"
            "If consumers already use it, do NOT force-push: reconcile manually (GIT_WORKFLOW.md).\n")
    endif()
else()
    set(BOOTSTRAP ON)
    if(LOCAL_LIB_RESULT EQUAL 0)
        message(FATAL_ERROR "[ERROR] ${REMOTE}/lib-export does not exist but a local 'lib-export' branch does.\n  Push it (git push ${REMOTE} lib-export) or delete it (git branch -D lib-export), then re-run.")
    endif()
    message("[CHECK] ${REMOTE}/lib-export not found: BOOTSTRAP mode (first export, lib-export will be created)")
endif()

# A stale local lib-export (unrelated to main) would make the split fail at the very end
if(LOCAL_LIB_RESULT EQUAL 0)
    run_git(_ merge-base main lib-export ALLOW_FAIL RESULT_VAR LOCAL_UNRELATED_RESULT)
    if(NOT LOCAL_UNRELATED_RESULT EQUAL 0)
        message(FATAL_ERROR
            "\n[ERROR] The local 'lib-export' branch shares no history with main (stale or orphan).\n"
            "Delete it (local only, the remote is untouched) and re-run:\n"
            "  git branch -D lib-export\n")
    endif()
endif()

run_git(BEHIND rev-list --count main..${REMOTE}/main)
if(NOT BEHIND EQUAL 0)
    message(FATAL_ERROR "[ERROR] Local main is behind ${REMOTE}/main by ${BEHIND} commit(s). Run 'git pull' first.")
endif()

if(BOOTSTRAP)
    set(HOTFIXES 0)
else()
    run_git(HOTFIXES rev-list --count main..${REMOTE}/lib-export)
    if(HOTFIXES EQUAL 0)
        message("[CHECK] No hotfixes to merge from ${REMOTE}/lib-export")
    else()
        message("[CHECK] ${HOTFIXES} commit(s) on ${REMOTE}/lib-export not yet in main (will be merged)")
    endif()
endif()

if(DEFINED DRY_RUN)
    message("")
    message("[DRY RUN] Would run:")
    if(NOT HOTFIXES EQUAL 0)
        message("  git subtree merge --prefix=mylib ${REMOTE}/lib-export -m \"Merge lib-export hotfixes into mylib/\"")
    endif()
    message("  git subtree split --prefix=mylib --rejoin --branch lib-export")
    message("  verify fast-forward + identical tree")
    if(DEFINED PUSH)
        message("  git push ${REMOTE} main && git push ${REMOTE} lib-export")
    endif()
    message("")
    return()
endif()

# ==============================================================================
# Step A: merge lib-export hotfixes into main
# ==============================================================================
if(NOT HOTFIXES EQUAL 0)
    message("[STEP A] Merging ${REMOTE}/lib-export into mylib/...")
    run_git(_ subtree merge --prefix=mylib ${REMOTE}/lib-export -m "Merge lib-export hotfixes into mylib/" ALLOW_FAIL RESULT_VAR MERGE_RESULT ERR_VAR MERGE_ERR)
    if(NOT MERGE_RESULT EQUAL 0)
        message(FATAL_ERROR
            "\n[ERROR] git subtree merge failed:\n${MERGE_ERR}\n\n"
            "If these are conflicts, resolve them under mylib/, then:\n"
            "  git add mylib/<file>\n  git commit\n"
            "and re-run this script. Nothing was pushed.\n")
    endif()
else()
    message("[STEP A] Skipped (nothing to merge)")
endif()

# ==============================================================================
# Step B: split mylib/ into lib-export
# ==============================================================================
message("[STEP B] git subtree split --prefix=mylib --rejoin --branch lib-export ...")
run_git(SPLIT_OUT subtree split --prefix=mylib --rejoin --branch lib-export)

# ==============================================================================
# Step C: verification
# ==============================================================================
message("[STEP C] Verifying...")

run_git(_ merge-base --is-ancestor ${REMOTE}/lib-export lib-export ALLOW_FAIL RESULT_VAR FF_RESULT)
if(BOOTSTRAP)
    set(FF_RESULT 0)
endif()
if(NOT FF_RESULT EQUAL 0)
    message(FATAL_ERROR
        "\n[ERROR] lib-export cannot fast-forward ${REMOTE}/lib-export. Do NOT force-push.\n"
        "See GIT_WORKFLOW.md, section 4 (Troubleshooting). Nothing was pushed.\n")
endif()

run_git(TREE_DIFF diff --stat main:mylib lib-export)
if(TREE_DIFF)
    message(FATAL_ERROR "\n[ERROR] main:mylib and lib-export differ:\n${TREE_DIFF}\nNothing was pushed.\n")
endif()

if(BOOTSTRAP)
    message("  - Bootstrap: nothing to fast-forward, lib-export is new")
else()
    message("  - lib-export fast-forwards ${REMOTE}/lib-export")
endif()
message("  - main:mylib and lib-export hold the same tree")

# ==============================================================================
# Step D: push
# ==============================================================================
if(DEFINED PUSH)
    message("[STEP D] Pushing main and lib-export to ${REMOTE} (no force)...")
    run_git(_ push ${REMOTE} main)
    run_git(_ push ${REMOTE} lib-export)
    message("  - Pushed")
else()
    message("[STEP D] Skipped. To publish:")
    message("  git push ${REMOTE} main")
    message("  git push ${REMOTE} lib-export")
    message("  (or re-run with -DPUSH=ON)")
endif()

message("")
message("========================================")
message("  lib-export is aligned with main")
message("========================================")
message("")
