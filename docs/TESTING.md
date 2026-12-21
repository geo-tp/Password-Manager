# Testing 1.1-beta2-r3 on an original K132

Record the build hash and launcher version. Use a spare microSD card and disposable text. Keep the previous working image and a private backup.

## Check password visibility

1. On **Settings → Pass mask**, select **2 seconds**, restart and check that the same choice appears. Open a disposable saved password. Press **v** and verify that it hides after about two seconds. Press **v** twice to hide it immediately.
2. Create a dummy entry. Confirm that the full 20-character suggestion appears. Edit a longer password past 20 and 40 characters, move the caret across rows and reopen the saved value. The wrap should add no characters.
3. Select **Off (saved)**, then cancel the confirmation with G0. Confirm that the previous timer still applies. Repeat and accept. The password preview and detail should now be visible. Master entry should still show asterisks.
4. Choose **Off (all)** using only a disposable vault. Confirm that the master prompt says **Master visible** and shows the text. Return to **5 seconds** before the remaining checks. No visibility change should send a USB keystroke.

## Check privacy and recovery

1. With USB disconnected, open Settings. Select **Vault lock**, move to a different choice, press G0 and confirm the old setting remains. Then deliberately set a 30-second lock for this test. Restore your preferred setting afterwards.
2. Create two disposable vaults with distinct names on a spare card. In timed mode, check for asterisks during master password entry, confirmation and opening. Account password editing should be visible. Never use a real secret.
3. Put two identical dummy entries in the first vault. Open **Pass**. It should start hidden. Press **v**, wait five seconds and check that it hides again. Press **v** twice to check manual hiding. Back out and reopen the field. It should be hidden.
4. Edit the second entry's note and save. Close and reopen the vault. Verify only the second note changed. Open the empty vault and check that it has no previous entries.
5. In the first vault, start another edit and let the lock expire. Wake the screen. Confirm that the field has disappeared, reopening requires the master password, and the pending edit was discarded.
6. Check a disposable copy on a separate already-full test card if available. Confirm a failed save closes the session and preserves the previous data. Stop and keep all files if recovery siblings appear. Do not intentionally pull power or remove a card during a write.
7. Use the [USB checklist](RELEASE.md#3-run-the-bench-tests) separately. Record the host, keyboard layout, score out of 14 and whether any text appeared on connect, cancel or reconnect. Record battery-first behavior separately.

Report only pass, fail or untested for each check. Keep all files and passwords private.

## Check the editor

1. Open **Settings → Editor test**. From `Cardpter`, move three places left with Fn held. Release Fn, insert `u` and confirm. Expect **Correct!**. Repeat and cancel with G0. Neither path should type on the host.
2. In a dummy note, type `0123456789abcdefghij,/`. Hold Fn with each arrow to reach both ends. Check that the line scrolls, the caret stops at the ends and releasing Fn before the arrow inserts nothing. Insert a character in the middle and undo it with DEL.
3. With **DEL clears** showing on a suggested value, move left once and press DEL. Only the character left of the caret should disappear. Check that a new untouched suggestion clears with one DEL.
4. Create two identical dummy entries. Find them by editing a search query in the middle. Select the second match, change its note, save, close and reopen the vault. Verify that only the selected entry changed.
5. Let a dummy edit time out with the caret in the middle. Wake the device and verify that the vault is locked, the field is hidden and the edit was discarded.

## Using a disposable vault

Create a vault with dummy data, add an entry and reopen it from microSD. In **My Passwords**, select the entry, select **User**, **Pass** or **Note**, then check the displayed field and layout. With the intended document focused, press **OK** on the detail screen to send that field. The app emits keyboard events, keeps the clipboard untouched and sends no final Enter. Press **m** to edit.

The input changes do not repair previously saved text. A literal `5` saved by an older version cannot be distinguished from a substituted `%`. The app never guesses or rewrites those values. Output is limited to printable ASCII that has a mapping in the chosen table. Keyboard layouts, modifier states, dead keys and host input methods still affect the result.
