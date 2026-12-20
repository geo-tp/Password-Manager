# What other forks have tried

Reviewed 21 December 2026 against [geo-tp v1.0](https://github.com/geo-tp/Password-Manager/tree/8fe00262fcfe7f83fc2712fdb9726a35e3e419f1). [The creator’s project write-up](https://www.hackster.io/geo-tp/password-manager-for-m5stack-cardputer-58799c) describes the original offline vault, SD storage, keyboard emulation and MVC design. Those are upstream contributions.

The [GitHub list of direct forks](https://api.github.com/repos/geo-tp/Password-Manager/forks?per_page=100) returned 15 entries including this project. Of the other 14, seven had only the upstream tip, six had changes on one or more branches, and one could not be verified. A further fork of hrootzel is listed separately. This is a source comparison of public branch tips, selected diffs, READMEs and pull requests. No third-party binaries were installed, no security ranking is implied, and no fork was merged.

## Where the projects differ

| Direct fork | Branch and source | What stands out |
| --- | --- | --- |
| nongxl | [main · 1c3d1d1](https://github.com/nongxl/Password-Manager/tree/1c3d1d123fe17520d7792682a0b7675e13fcbc72) | CSV import, Pinyin input, Chinese UI, multi-field search and a USB keyboard utility. Useful ideas for accessibility and diagnostics. Bulk import would need a plan for protecting the export file. |
| hrootzel | [main · 526de8e](https://github.com/hrootzel/Password-Manager/tree/526de8e695e875afd4334e915d7db19c33a48ae6) and [develop · 42e517d](https://github.com/hrootzel/Password-Manager/tree/42e517de7d08637b9e981b39bb26e98efa51df0f) | BLE and desktop utilities. Development adds staged saves, backups, an editor and a different vault format. Keep that format separate until migration has dedicated tests. |
| pimentelleo | [main · 2d7f22c](https://github.com/pimentelleo/Password-Manager/tree/2d7f22c7f6d31f4fc37611643f13f0d18f0acd9b) · [PR 4](https://github.com/geo-tp/Password-Manager/pull/4) | BLE keyboard pairing and layout work. Wired USB remains the first target here. |
| godevpy | [main · 2d7f22c](https://github.com/godevpy/Password-Manager/tree/2d7f22c7f6d31f4fc37611643f13f0d18f0acd9b) | The same commit as pimentelleo. Counted once when comparing implementations. |
| keith-com-de | [main · 91651a7](https://github.com/keith-com-de/Password-Manager/tree/91651a780bad525f52458291b53ade70d203ca68) · [PR 9](https://github.com/geo-tp/Password-Manager/pull/9) | Asks whether to send Enter after typing. This fork leaves submission to the host user. |
| andrzejsantocki | [fix/welcome-any-key · 4e96e32](https://github.com/andrzejsantocki/Password-Manager/tree/4e96e329b7b65e1b99688e8f5147004087b3446e) · [PR 10](https://github.com/geo-tp/Password-Manager/pull/10) | Welcome key handling, selected-row deletion, field order and hold-to-submit. Main alone would miss this work. |

### Other public branch tips

The following repositories advertised only `main` at the same commit as v1.0, `8fe0026`. A matching tip says nothing about private work or future plans.

- [cphenrique](https://github.com/cphenrique/Password-Manager)
- [Zyther](https://github.com/Zyther/password-manager-puter)
- [Nescript](https://github.com/Nescript/Password-Manager)
- [rgomez31UAQ](https://github.com/rgomez31UAQ/Passkey-CardPuter)
- [jasonthomashorn](https://github.com/jasonthomashorn/Password-Manager)
- [ytnydv](https://github.com/ytnydv/Password-Manager)
- [LJscript](https://github.com/LJscript/Password-Manager)

[NN1626](https://github.com/nn1626/Password-Manager) appeared in the fork list but its public page returned 404 and Git could not read its branches. No feature assumptions were made. The extra [dimanus fork](https://github.com/dimanus/Password-Manager/tree/526de8e695e875afd4334e915d7db19c33a48ae6) shares hrootzel's main commit.

## Priorities for this fork

1. **Make a failed send explainable.** Compare a known sample with actual host input. Separate device readiness, transport failure, layout mismatch and host focus. Publish the [bench matrix](RELEASE.md) with results only after physical tests.
2. **Test recovery and vault boundaries.** Reproduce partial writes, read-back errors, failed renames and stale state using dummy data. Add physical recovery results before claiming resilience.
3. **Make the device easier to use in public.** Evaluate masked fields and a deliberate temporary reveal. Test long labels and keyboard navigation with multiple layouts.
4. **Defer transfers and new vault formats.** Require an explicit threat model, migration and rollback tests, and independent review before expanding to wireless transport, import or format changes.

For a repeat review, list direct forks, run `git ls-remote --heads` against each public clone URL, and compare distinct tips with the upstream commit. Check non-default branches, note inaccessible projects and distinguish duplicate commits from new implementations.
