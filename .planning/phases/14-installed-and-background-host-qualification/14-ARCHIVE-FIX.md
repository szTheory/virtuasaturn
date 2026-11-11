# Archive identity correction

The second native canonical attempt passed copied runtime checks, then exact identity validation rejected the installed archive because Apple install-time ranlib changed three bytes in the archive index timestamp. Member contents and header identity matched. See 14-VALIDATION.md for retained failed reports.

The Apple-only CMake rule now applies the local tool's deterministic `ranlib -D` after core archive creation and after the standard install indexing. This preserves the strict SHA256 comparison, including the archive index; no normalization or ignored byte range was added to validation. Other platforms retain their existing archive commands. No dependencies, limits or native launch paths changed.

Verification: AppKit-OFF core configure/build passed. Actual `cmake --install` into an isolated temporary prefix produced identical build and installed archive bytes. Repeating deterministic indexing left the installed digest unchanged. The prefix was cleaned automatically. Full native/sanitizer acceptance remains pending the next bounded canonical pair.
