# Testing 1.1-beta2 on an original K132

Record the build hash and launcher version. Use a spare microSD card and disposable text. Keep the previous working image and a private backup.

## Check the editor

1. Open **Settings → Editor test**. From `Cardpter`, move three places left with Fn held. Release Fn, insert `u` and confirm. Expect **Correct!**. Repeat and cancel with G0. Neither path should type on the host.
2. In a dummy note, type `0123456789abcdefghij,/`. Hold Fn with each arrow to reach both ends. Check that the line scrolls, the caret stops at the ends and releasing Fn before the arrow inserts nothing. Insert a character in the middle and undo it with DEL.
3. With **DEL clears** showing on a suggested value, move left once and press DEL. Only the character left of the caret should disappear. Check that a new untouched suggestion clears with one DEL.
4. Create two identical dummy entries. Find them by editing a search query in the middle. Select the second match, change its note, save, close and reopen the vault. Verify that only the selected entry changed.
5. Let a dummy edit time out with the caret in the middle. Wake the device and verify that the vault is locked, the field is hidden and the edit was discarded.

## Using a disposable vault

Create a vault with dummy data, add an entry and reopen it from microSD. In **My Passwords**, select the entry, select **User**, **Pass** or **Note**, then check the displayed field and layout. With the intended document focused, press **OK** on the detail screen to send that field. The app emits keyboard events, keeps the clipboard untouched and sends no final Enter. Press **m** to edit.

The input changes do not repair previously saved text. A literal `5` saved by an older version cannot be distinguished from a substituted `%`. The app never guesses or rewrites those values. Output is limited to printable ASCII that has a mapping in the chosen table. Keyboard layouts, modifier states, dead keys and host input methods still affect the result.
