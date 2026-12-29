# Changelog

## [0.3.8](https://github.com/szTheory/virtuasaturn/compare/v0.3.7...v0.3.8) (2026-12-29)


### Bug Fixes

* **release:** publish only after the tagged build succeeds ([9cc1389](https://github.com/szTheory/virtuasaturn/commit/9cc13892f99d520d479652a414e61a7731f17c5d))


### Miscellaneous Chores

* **release:** record the v0.3.8 rehearsal ([c8a81c9](https://github.com/szTheory/virtuasaturn/commit/c8a81c9a4324ab49182ecc2571f02225d2ba09f0))

## [0.3.7](https://github.com/szTheory/virtuasaturn/compare/v0.3.6...v0.3.7) (2026-12-22)


### Features

* **76-01:** extend the VCR byte lanes to VCRB, VCRC and VCRD ([9edc4de](https://github.com/szTheory/virtuasaturn/commit/9edc4deb658a266df1c73dd637aa10334a78d23a))
* **76-01:** model the VCRA byte lanes at 0xFFFFFE62 ([4598afb](https://github.com/szTheory/virtuasaturn/commit/4598afba3175a3ce4fc6c6533a2c2f4f40fb4997))
* **76-02:** record VCRA-VCRD in the capture and register tables ([6eca320](https://github.com/szTheory/virtuasaturn/commit/6eca32058b24622218a4526d1adf584ee9c3b3b6))
* **77-01:** record the device models in the check.py evidence map ([84c1a23](https://github.com/szTheory/virtuasaturn/commit/84c1a2381a3ce5d3aa8724a865bdea3bbb66dc14))
* **77-01:** record the device models on the installed evidence route ([c387f97](https://github.com/szTheory/virtuasaturn/commit/c387f970c9fbdd2a68dede1d14d9380f8b48a946))
* **77-03:** pin core.yml checkouts and add PR-only concurrency ([c34873b](https://github.com/szTheory/virtuasaturn/commit/c34873bd61f989eed5b01d004a4b41280ec4dd40))
* **77-03:** pin remaining checkouts and add pr-title concurrency ([af45980](https://github.com/szTheory/virtuasaturn/commit/af45980be740724822f8dfedc6e78c9301e858c4))
* **78-01:** emit discovery progress fields from the C probe ([3b47da6](https://github.com/szTheory/virtuasaturn/commit/3b47da6ad8d0e118d9695c2ca5563b497227929c))
* **78-01:** report three progress observations on the discovery run ([ecb1c83](https://github.com/szTheory/virtuasaturn/commit/ecb1c837b6701e899c248959b540835185e9304a))
* **78-02:** add the probe-vs-probe cross-disc comparison mode ([74fa945](https://github.com/szTheory/virtuasaturn/commit/74fa945aa18cdd7b8859f90903d4e4d994d2a5e0))
* **78-02:** author the synthetic second descriptor and record determinism ([e1a9493](https://github.com/szTheory/virtuasaturn/commit/e1a9493cc045e1c11f61c360b7be7a1056baee19))
* **78-02:** enforce the peer identity, claim and privacy controls ([9c5ebcf](https://github.com/szTheory/virtuasaturn/commit/9c5ebcfa136cd33902c8dbb6aa2a9f55cd30bbb5))
* **78-03:** assert the region map, default and child threading ([a3d7b99](https://github.com/szTheory/virtuasaturn/commit/a3d7b991b13506373313e78e7350540017cd8db3))
* **78-03:** thread a --region option from the parser to the core callback ([11f21cb](https://github.com/szTheory/virtuasaturn/commit/11f21cb134eaaf0cd9fc56d7cfa23ed07e1fff3e))
* **78-04:** add the bounded post-anchor window and --replay-cross mode ([94563d0](https://github.com/szTheory/virtuasaturn/commit/94563d04c54c4d14aeec75af0e9dccdb772089c9))
* **78-04:** prove the prefix decision and refusal-record privacy ([5f45276](https://github.com/szTheory/virtuasaturn/commit/5f45276adf652dd4d201f73b9e6393f20b9492ef))
* **78-04:** static-check the comparison schema and document --replay-cross ([719a435](https://github.com/szTheory/virtuasaturn/commit/719a435c7fe8676706b2e0e63231d6615092d56e))
* **79-02:** move release identity to 0.3.7 and milestone v1.15 ([16da7d3](https://github.com/szTheory/virtuasaturn/commit/16da7d3ae3ec7780d9fc86fe12048ed92d6ca2e1))


### Bug Fixes

* **76-02:** decide a register stop before the stop-frame command delta ([9b9398f](https://github.com/szTheory/virtuasaturn/commit/9b9398fe09cb7a96b887a1e67f5969c07376fe61))
* **76:** WR-01 control the VCRB/C/D stop, reset, mask and decode entries ([7d1c00a](https://github.com/szTheory/virtuasaturn/commit/7d1c00a36d2d494723a32bc271b417f36e2db43d))
* **78:** CR-01 phase-check each post-anchor sample pair ([5e10cb4](https://github.com/szTheory/virtuasaturn/commit/5e10cb4ff55dba5b2f12d36b670f5c3c69336585))
* **78:** CR-02 emit cross-disc records in CROSS_DISC_KEYS order ([e18ee97](https://github.com/szTheory/virtuasaturn/commit/e18ee9751581ba170317b5c9da7a563a3438c496))
* **78:** keep the probe source under the review size limit ([71ba14e](https://github.com/szTheory/virtuasaturn/commit/71ba14ee193575bd40b334371a7c3be91829422b))
* **78:** WR-01 lint refusal records and reserve them for evidence ([c2db373](https://github.com/szTheory/virtuasaturn/commit/c2db373d2fdcdc1de51995319582efaca18cf61c))
* **78:** WR-02 report an undefined prefix when an anchor is absent ([94f94ba](https://github.com/szTheory/virtuasaturn/commit/94f94baf383d0e1461bae2f5cba7fcca814ef609))
* **78:** WR-03 type-check cd_boot fields at the record trust boundary ([4fe9c89](https://github.com/szTheory/virtuasaturn/commit/4fe9c890806710aec89156d3a24a98cc51ec3d42))
* **78:** WR-04 reserve insufficient_evidence for the refusal path ([6d2653d](https://github.com/szTheory/virtuasaturn/commit/6d2653daa1ae769c583de8a59de7277b457906e5))
* **79:** IN-01 drop the duplicated debt section from the notes template ([b834c89](https://github.com/szTheory/virtuasaturn/commit/b834c894c0cca9f1e4148f517068e4bbb000098f))
* **79:** IN-02 make the INSTALL.md verify command shell-safe ([9330370](https://github.com/szTheory/virtuasaturn/commit/93303707ba033c3fd3940bf52846a564662a0afe))
* **79:** IN-03 align the route record reference with the reduced record ([eb5aecd](https://github.com/szTheory/virtuasaturn/commit/eb5aecdc511633729276ac4ad681d55419e75015))
* **79:** record the v0.3.7 release evidence ([642292a](https://github.com/szTheory/virtuasaturn/commit/642292a15435dd7ce8615e031443ba8669a9c92f))
* **79:** WR-01 make the ES-DE route verify command shell-safe ([9573588](https://github.com/szTheory/virtuasaturn/commit/957358877708b3cccdf4e148148f5a9b700d8063))
* **79:** WR-02 ground the reduced-record basis in verifiable demo evidence ([c434abe](https://github.com/szTheory/virtuasaturn/commit/c434abec3c59aa5a8fd122af20862ec6d6306a00))
* **79:** WR-03 make the publication handoff match the automation ([7465254](https://github.com/szTheory/virtuasaturn/commit/74652546fbc5da7ea92ffb0116031da2ecbb5c8d))
* **79:** WR-04 reconcile the Deck-record digest with the --publish gate ([db39fe7](https://github.com/szTheory/virtuasaturn/commit/db39fe737bc6071d30db82c9d479a7dd09bc1040))
* **79:** WR-05 point libretro-core notes references at v0.3.7 ([1936f2d](https://github.com/szTheory/virtuasaturn/commit/1936f2d937ae35807d4b59e42ecc183284064ae8))
* **79:** WR-06 validate SOURCE_DATE_EPOCH early and gate its overridable form ([4a34d01](https://github.com/szTheory/virtuasaturn/commit/4a34d01d63aed8f36371b1187c2dbab5d7ba49c3))

## [0.3.6](https://github.com/szTheory/virtuasaturn/compare/v0.3.5...v0.3.6) (2026-12-21)


### Features

* **release:** render the standard notes when none are authored ([4561cc4](https://github.com/szTheory/virtuasaturn/commit/4561cc4958a6504c819445b3b46da9844b1a8efe))

## [0.3.5](https://github.com/szTheory/virtuasaturn/compare/v0.3.4...v0.3.5) (2026-12-21)


### Bug Fixes

* **release:** make the doc tarball references version-independent ([40eba8c](https://github.com/szTheory/virtuasaturn/commit/40eba8c89ee549d40449daebc8de498a1f5a3724))

## [0.3.4](https://github.com/szTheory/virtuasaturn/compare/v0.3.3...v0.3.4) (2026-12-21)


### Bug Fixes

* **release:** bump the doc version sites in release-please ([d2cf8d9](https://github.com/szTheory/virtuasaturn/commit/d2cf8d941922990c08899fc22ea1b037cd7ee0b2))

## [0.3.3](https://github.com/szTheory/virtuasaturn/compare/v0.3.2...v0.3.3) (2026-12-21)


### Bug Fixes

* **release:** annotate the version sites so release-please bumps them ([a92fcdb](https://github.com/szTheory/virtuasaturn/commit/a92fcdb08c0af021008d04c7510ea86c5529f6ff))

## [0.3.2](https://github.com/szTheory/virtuasaturn/compare/v0.3.1...v0.3.2) (2026-12-21)


### Bug Fixes

* **scu:** drop the always-true unsigned D0R bound ([90c4f5e](https://github.com/szTheory/virtuasaturn/commit/90c4f5e8f5da8e0baceeb401c4173d52c7d0f51c))

## [0.3.1](https://github.com/szTheory/virtuasaturn/compare/v0.3.0...v0.3.1) (2026-12-21)


### Features

* **69-01:** land the internal retail seam and reset-vector probe ([f29c65f](https://github.com/szTheory/virtuasaturn/commit/f29c65f59eaa8649272c07883ede81209b8b895d))
* **69-01:** prove the retail map with the probe self-test ([43d09b2](https://github.com/szTheory/virtuasaturn/commit/43d09b2e6b3aa856a73f1f054432916a16df7932))
* **69-02:** hash deterministic frame boundaries over explicit fields ([2c4fc08](https://github.com/szTheory/virtuasaturn/commit/2c4fc084a7ae73b68e4ac583e7df980b163daced))
* **69-02:** name the boot stage, stall record and bounded frame loop ([572f79e](https://github.com/szTheory/virtuasaturn/commit/572f79e2266f07b885d1e61524e1faa652823bf9))
* **69-03:** prove every refusal and the static exclusion scan ([1f3fa46](https://github.com/szTheory/virtuasaturn/commit/1f3fa4656a0efb9a6eccc71fa6d068dc008246bf))
* **69-03:** verify the descriptor, BIOS and disc before the probe runs ([e3a90dc](https://github.com/szTheory/virtuasaturn/commit/e3a90dc788847b84cc715024f59cfe6733f66ce3))
* **70-01:** add SH-2 on-chip register seam with CCR and BCR1 ([d0bec54](https://github.com/szTheory/virtuasaturn/commit/d0bec54f49c8d333be3e2b5ac9817e7c1d89bc5c))
* **70-02:** model BSC, SBYCR and the single-channel FRT ([2747383](https://github.com/szTheory/virtuasaturn/commit/274738337cf684afbafa32922dd5274adc63a344))
* **70-02:** model the INTC and DMAC plain-state registers ([75ac45e](https://github.com/szTheory/virtuasaturn/commit/75ac45e981268b44ce30a01442f9442768b96e79))
* **70-03:** add opt-in on-chip discovery mode and bounded access list ([7c5e0d9](https://github.com/szTheory/virtuasaturn/commit/7c5e0d92d5b82fbd3048f4747cecbe2babf602fb))
* **70-03:** admit cache and SDRAM spaces as documented no-ops ([b9bbcad](https://github.com/szTheory/virtuasaturn/commit/b9bbcad9b0e10c5df8e69fc677d6334380cee3c4))
* **70-04:** accept owner and driver descriptor shapes ([a4a74c7](https://github.com/szTheory/virtuasaturn/commit/a4a74c799a093f29506260666dd8afa0f31259a5))
* **71-01:** add the retail SMPC engine and next-tick COMREG completion ([d86cc75](https://github.com/szTheory/virtuasaturn/commit/d86cc75aa6c438ceced86aa9d925b40ef00a2196))
* **71-01:** harden the SMPC byte map, refusals and alias stage ([3af976b](https://github.com/szTheory/virtuasaturn/commit/3af976bd6b71d2785346078b6449d573d257c001))
* **71-02:** answer the eleven SMPC commands with documented effects ([52684bd](https://github.com/szTheory/virtuasaturn/commit/52684bd825ad6e14b785d5483dc184c9d60e06ee))
* **71-02:** build the INTBACK status, area and pad payload ([6703fa1](https://github.com/szTheory/virtuasaturn/commit/6703fa11098a9ee8566ec35c22120aedd2835dcb))
* **71-03:** model the SMPC as SCU internal source 7 ([1d19c8c](https://github.com/szTheory/virtuasaturn/commit/1d19c8cf32a858b33f2efb215db461b0847dac5f))
* **71-03:** raise SCU source 7 on INTBACK completion ([86a588b](https://github.com/szTheory/virtuasaturn/commit/86a588bf0141cd1ecbd36f546a7fdbdb4bc609ac))
* **71-04:** emit the SMPC discovery arrays and update the driver schema ([1ad4a46](https://github.com/szTheory/virtuasaturn/commit/1ad4a46be00787a22ac5a608a839bdbe9d8f8d3b))
* **71-04:** log SMPC accesses and COMREG commands in discovery ([19b57b4](https://github.com/szTheory/virtuasaturn/commit/19b57b49c2abe2f625630f6072423238e2f49e1d))
* **72-01:** admit retail RSEL at 0x25FE00C4 through the probe ([5f5c56c](https://github.com/szTheory/virtuasaturn/commit/5f5c56caf472280ab3500da69540846dadd83f32))
* **72-01:** model the manual's full SCU register block ([7076cc3](https://github.com/szTheory/virtuasaturn/commit/7076cc33b1020c87040602f172ed09454ac683db))
* **72-02:** model the retail VDP2 counters at PAL timing ([6605226](https://github.com/szTheory/virtuasaturn/commit/6605226f6792d625ae7c0da867173e3416bbb919))
* **72-02:** parameterize the SCU raster geometry and install PAL at retail reset ([b93203c](https://github.com/szTheory/virtuasaturn/commit/b93203c06efb2aa6fa95c0117a85db0e20978920))
* **72-03:** prove external input 16 delivery in the SCU self-test ([882ea85](https://github.com/szTheory/virtuasaturn/commit/882ea85cb2e11b266f3727b9842c8546ad46ac58))
* **72-03:** unify SCU sources and admit retail interrupts ([3f888c6](https://github.com/szTheory/virtuasaturn/commit/3f888c6255c62d746e8ed6971ada8308a6cf4922))
* **72-04:** extend discovery to the retail SCU and VDP2 windows ([a0ef368](https://github.com/szTheory/virtuasaturn/commit/a0ef368efc98ff49ab2a03125b5939ae68277452))
* **73-01:** admit ICR byte access at 0xFFFFFEE0/0xFFFFFEE1 ([506b97f](https://github.com/szTheory/virtuasaturn/commit/506b97f74d3b0ea1c7ba71bac99100fe347dcbad))
* **73-01:** prove discovery and stage coverage for the ICR bytes ([e40282b](https://github.com/szTheory/virtuasaturn/commit/e40282b49c0253cc8c3686b8c1c881ee9989c3bd))
* **73-02:** add the CS2 window, next-tick completion and SCU input 16 ([fbd0121](https://github.com/szTheory/virtuasaturn/commit/fbd01216c82fd6425c562038e4defbcd80bcb355))
* **73-02:** complete the 15-command subset, standard report and auth ([9a5ceba](https://github.com/szTheory/virtuasaturn/commit/9a5cebaf316d9901236daab1ff0b3d8ec4bde03e))
* **73-03:** serve MODE1 sectors through the retail provider seam ([8d6eb28](https://github.com/szTheory/virtuasaturn/commit/8d6eb28e58b8dc16cb8ef9185d416b2967dc57e9))
* **73-03:** supply the verified disc sectors and cue-derived TOC from the probe ([c246b51](https://github.com/szTheory/virtuasaturn/commit/c246b513fa84caa7a430d7c948b981e63d9d2e68))
* **73-04:** expose discovery on the owner run and document the CD keys ([cd6ce14](https://github.com/szTheory/virtuasaturn/commit/cd6ce146be5f19ed0dfd75911dacd4acb39a7aa7))
* **73-04:** record CD accesses, commands and the boot-sector outcome ([7db047f](https://github.com/szTheory/virtuasaturn/commit/7db047fa54e30128b808bcaa616cdee4a49d94c5))
* **74-01:** typed CPU reset states and the discovery cpus key ([798e4ca](https://github.com/szTheory/virtuasaturn/commit/798e4ca244fbc9de85050ba74d95cedebfe8208f))
* **74-02:** model IPRA and VCRWDT byte access and prove the lanes ([b951b4b](https://github.com/szTheory/virtuasaturn/commit/b951b4b3b2303667c158ca0ff72a0cbf5b55aa24))
* **74-03:** add the synthetic MDFNSVST fixture and capture stub ([17ae911](https://github.com/szTheory/virtuasaturn/commit/17ae9114244c4c1b7d629dd1240d22a01a763161))
* **74-03:** decode MDFNSVST by name and hash guest-order WorkRAM ([796fea6](https://github.com/szTheory/virtuasaturn/commit/796fea6ac3ebc7f80c2db3a6e7faf37eb17e6996))
* **74-04:** append the discovery-only frames sample and command accessor ([7a708e2](https://github.com/szTheory/virtuasaturn/commit/7a708e23af545338f263edde93e3126e35061d8a))
* **74-04:** capture the pinned core and compare it per frame ([ad150cf](https://github.com/szTheory/virtuasaturn/commit/ad150cf62ae943b4dcd261e63f2f1e929db36185))
* **74-05:** add the report linter and its synthetic self-test ([2d6cf8c](https://github.com/szTheory/virtuasaturn/commit/2d6cf8c725d89c829294cf1701050133f9e3938b))
* **75-01:** model IPRB byte lanes and replace the word-only discovery case ([8ae565d](https://github.com/szTheory/virtuasaturn/commit/8ae565dfe5b2c08fae4ea193cab79e3b9f33ef09))
* **75-02:** add the bounded landmark-aligned checkpoint replay ([e828d0f](https://github.com/szTheory/virtuasaturn/commit/e828d0f60a0e9f95e30a7ae86f74649de41bd151))
* **75-02:** extract the WorkRAM landmark and record its sampling phase ([02cb8ac](https://github.com/szTheory/virtuasaturn/commit/02cb8ac31e7d8f3f674f69fafc82483a26d9a79d))


### Bug Fixes

* **69:** CR-01 bound the BIOS read to the allocated buffer ([2b65aca](https://github.com/szTheory/virtuasaturn/commit/2b65aca84b8104a688bb4737923233e4bfc0d987))
* **69:** CR-02 model retail exception entry instead of a false data fault ([df7ce3a](https://github.com/szTheory/virtuasaturn/commit/df7ce3a2a220d8042b22d2797b39b0d4fd14fef7))
* **69:** WR-01 exercise the BIOS cache-through alias in the map self-test ([f5c44d7](https://github.com/szTheory/virtuasaturn/commit/f5c44d70a511d62638076b57c69e52f036b79e2a))
* **69:** WR-02 include the VDP2 register block in the boot-stage window ([df9dfc6](https://github.com/szTheory/virtuasaturn/commit/df9dfc635a7f796aa123f19f87702c298da58abd))
* **69:** WR-03 refuse an unreadable probe record as a typed error ([27730da](https://github.com/szTheory/virtuasaturn/commit/27730dacaae01f862a9e0240a524876e8b80e323))
* **69:** WR-04 run the probe on the bytes that were digest-verified ([5ec96c8](https://github.com/szTheory/virtuasaturn/commit/5ec96c8611f07a61d84cfce3f66c5f097f3480e4))
* **69:** WR-05 refuse FIFO or device descriptor and cue paths ([7c695a3](https://github.com/szTheory/virtuasaturn/commit/7c695a39830dfd5286e5d9a03881221cef690317))
* **69:** WR-06 cover the repository-internal record-path refusal ([011351a](https://github.com/szTheory/virtuasaturn/commit/011351a309666d7f505e629f733bc71b91bf40f0))
* **69:** WR-09 accept symlinked descriptor and cue paths ([d9e92fd](https://github.com/szTheory/virtuasaturn/commit/d9e92fd586371a2878778975617830675f05d90a))
* **70:** WR-01 mask SBYCR reserved bits on write ([272851c](https://github.com/szTheory/virtuasaturn/commit/272851c40d97f3ad459395fe2ea24ecc1d9983d3))
* **70:** WR-03 single-source the discovery entry and bound ([9771a11](https://github.com/szTheory/virtuasaturn/commit/9771a11718688c6cf9c77b2473559ae3e483bb48))
* **70:** WR-04 drop unreachable BSC +2 address guards ([c0ba544](https://github.com/szTheory/virtuasaturn/commit/c0ba5449112612664112cf9436ce2a4d023af193))
* **71:** WR-01 keep a pending SMPC interrupt across an IMS unmask ([7a931b4](https://github.com/szTheory/virtuasaturn/commit/7a931b4c9d72910a0d59b85bdb9c450034d49255))
* **71:** WR-02 drop the impossible NULL command guard in vs_smpc_tick ([5b7f61e](https://github.com/szTheory/virtuasaturn/commit/5b7f61ec66cc2bc082fe1ff676c43d9a3b47b57e))
* **72:** CR-01 make the VDP2 discovery predicate register-granular ([e04cdfd](https://github.com/szTheory/virtuasaturn/commit/e04cdfdc0a2385c938f17c6f5cedcdc8b65e774a))
* **72:** WR-01 guard vs_scu_reset_pal against invalid frame lengths ([3a8c557](https://github.com/szTheory/virtuasaturn/commit/3a8c557ba725276cf1489ef6e6564b244970b27a))
* **72:** WR-02 run the SCU/VDP2 probe self-tests from the driver ([fd64be0](https://github.com/szTheory/virtuasaturn/commit/fd64be01fc8e00cda6783ccebae93e1760003e2c))
* **73:** CR-01 gate CD command issue on pending, not guest-clearable CMOK ([0fb5dd7](https://github.com/szTheory/virtuasaturn/commit/0fb5dd7e2cd463bca061e8a53df60553737d9263))
* **73:** IN-01/IN-02/IN-03 alias stage cases, owner flag and end transfer ([5c4f36a](https://github.com/szTheory/virtuasaturn/commit/5c4f36a6cfa25876aeee7abe4d73b5f8447dd262))
* **73:** WR-01 refuse an unsupported cue TRACK type ([12fba7c](https://github.com/szTheory/virtuasaturn/commit/12fba7c539accd20e3fb4c57c60f56df8faf766a))
* **73:** WR-02 surface a CD completion refusal as a typed fault and log entry ([021ff56](https://github.com/szTheory/virtuasaturn/commit/021ff56eb2a9e7c8f2c4120e4a3c85e353608d9c))
* **73:** WR-03 read the full 32-bit first-read address for cd_boot.entry_pc ([a585a8d](https://github.com/szTheory/virtuasaturn/commit/a585a8d3ff518750dd2e7c9ad374ff1125f60f0a))
* **73:** WR-04 report staged blocks for 0x51 with a source installed ([3e74f3b](https://github.com/szTheory/virtuasaturn/commit/3e74f3be584b3059fb777cc0b9dd41229ee78d98))
* **74:** CR-01 remove the shadowed two-argument _stop_register ([c6b66d7](https://github.com/szTheory/virtuasaturn/commit/c6b66d7e7a6ff361c4337ec258c33c00fda1f67b))
* **74:** CR-02 use the 1-based stop tick for the comparison grid ([fcf7a8c](https://github.com/szTheory/virtuasaturn/commit/fcf7a8c99f069ac581930913f9671c3ecc34b985))
* **74:** WR-01 refuse a non-object JSON record with a typed schema code ([fbf44e6](https://github.com/szTheory/virtuasaturn/commit/fbf44e65e2ffc3c64e6efa43cb4434ecb8caa9ba))
* **74:** WR-01 refuse an oversized discovery record with a typed error ([9e1540f](https://github.com/szTheory/virtuasaturn/commit/9e1540f0ae35762bf6b724721788b6a1ad3b3d28))
* **74:** WR-02 scope the register verdict to the stop frame ([3932fb9](https://github.com/szTheory/virtuasaturn/commit/3932fb97539543651c0bab0cf2de5ff84ebc82ee))
* **74:** WR-02 unload only after a successful core load ([2057192](https://github.com/szTheory/virtuasaturn/commit/20571922769fac1a81dea27007c5f3c8fc68ff4b))
* **74:** WR-03 keep wrong-width IPRB/VCR byte accesses a refusal ([a66aeb0](https://github.com/szTheory/virtuasaturn/commit/a66aeb07b872222024d4eff1c483728e99c34ea1))
* **74:** WR-04 isolate the two capture runs' save directories ([83c1f52](https://github.com/szTheory/virtuasaturn/commit/83c1f527b76e43c337a2753e0645feaa30918ccc))
* **75-03:** compare register writes against documented reset values (WR-03) ([6402f55](https://github.com/szTheory/virtuasaturn/commit/6402f554b397848692fa5396ae608e9619f40608))
* **75:** CR-01 decide the stop frame when a stop register is identified ([3de1288](https://github.com/szTheory/virtuasaturn/commit/3de1288d718353a4cde14a95f0ec26f3f1f72d04))
* **75:** CR-01 select reference register samples by tick ([faea297](https://github.com/szTheory/virtuasaturn/commit/faea2978a0037c733099c5354af2ef2895fa7f6d))
* **75:** WR-01 compare register writes against writable-bit masks ([34993c3](https://github.com/szTheory/virtuasaturn/commit/34993c3d036923dc3d1fbfdd23f46e777541c064))
* **75:** WR-01 decode and capture VCRA so a real run carries it ([43353e3](https://github.com/szTheory/virtuasaturn/commit/43353e3c61bb740a776fcdedb0760a1848cfd16e))
* **75:** WR-02 decide the replay anchor and report anchor alignment ([488d3af](https://github.com/szTheory/virtuasaturn/commit/488d3afaba73eeb865b3423918951e02d99e6ca6))
* **75:** WR-02 refuse malformed frame keys and fault addresses ([25ba8a3](https://github.com/szTheory/virtuasaturn/commit/25ba8a3ae84dc422eecfedd7b64571d29eee11ac))
* **75:** WR-03 compute anchor_pc_match in the replay refusal record ([780f7c5](https://github.com/szTheory/virtuasaturn/commit/780f7c5ce6472f4aa5a936e1307dedf920ecb40e))
* **75:** WR-03 refuse malformed record index keys with a typed code ([3ed667b](https://github.com/szTheory/virtuasaturn/commit/3ed667b8e3ab80810125cc4da32f16fbc4647fa1))
* **75:** WR-04 bound frames_observed in sample_grid ([77ec338](https://github.com/szTheory/virtuasaturn/commit/77ec338b04f275f69647da2b31c08b576be4a54e))
* **75:** WR-04 exclude command observables from the stop-frame absolute test ([456eab7](https://github.com/szTheory/virtuasaturn/commit/456eab7b0a9e31135151465b5c6018bca48f5ed5))
* **75:** WR-05 add VCRA to the stop-register map and baseline ([cbc44a7](https://github.com/szTheory/virtuasaturn/commit/cbc44a71edafe7368903c18052f872992b1b5ac1))

## [0.3.0](https://github.com/szTheory/virtuasaturn/compare/v0.2.0...v0.3.0) (2026-12-19)


### Features

* v1.13 VDP1 fidelity — indexed-colour sprites and one-level call/return ([#2](https://github.com/szTheory/virtuasaturn/issues/2)) ([7ec7bf2](https://github.com/szTheory/virtuasaturn/commit/7ec7bf2055c5226536b3b2d0539a333b807e2a03))


### Bug Fixes

* **release:** hand-maintain the extra-files at 0.3.0 and finish the tidy-up ([#6](https://github.com/szTheory/virtuasaturn/issues/6)) ([1b454f0](https://github.com/szTheory/virtuasaturn/commit/1b454f0c12d76f9becdc4b9802b5e899faf043a8))
* **release:** make release-please produce 0.3.0 after a squash merge ([#4](https://github.com/szTheory/virtuasaturn/issues/4)) ([5e319f9](https://github.com/szTheory/virtuasaturn/commit/5e319f9ea1abc3d1110bac18f37b186b54e65213))

## [0.3.0](https://github.com/szTheory/virtuasaturn/compare/v0.2.0...v0.3.0) (2026-12-19)


### Features

* v1.13 VDP1 fidelity — indexed-colour sprites and one-level call/return ([#2](https://github.com/szTheory/virtuasaturn/issues/2)) ([7ec7bf2](https://github.com/szTheory/virtuasaturn/commit/7ec7bf2055c5226536b3b2d0539a333b807e2a03))


### Bug Fixes

* **release:** make release-please produce 0.3.0 after a squash merge ([#4](https://github.com/szTheory/virtuasaturn/issues/4)) ([5e319f9](https://github.com/szTheory/virtuasaturn/commit/5e319f9ea1abc3d1110bac18f37b186b54e65213))

## [0.2.1](https://github.com/szTheory/virtuasaturn/compare/v0.2.0...v0.2.1) (2026-12-19)


### Features

* v1.13 VDP1 fidelity — indexed-colour sprites and one-level call/return ([#2](https://github.com/szTheory/virtuasaturn/issues/2)) ([7ec7bf2](https://github.com/szTheory/virtuasaturn/commit/7ec7bf2055c5226536b3b2d0539a333b807e2a03))

## [0.2.0](https://github.com/szTheory/virtuasaturn/compare/v0.1.0...v0.2.0) (2026-12-18)


### Features

* **57-01:** refuse prose paths in live verification declarations ([35f192a](https://github.com/szTheory/virtuasaturn/commit/35f192a5d5e73fe0770a7ebd3fc584102a3a1940))
* **57-01:** run the live declaration scan in process_brakes_contract ([207682e](https://github.com/szTheory/virtuasaturn/commit/207682ee61c2a1b25e4b792e6281083d08473600))
* **57-01:** split the verification fingerprint into behavior and docs digests ([5b1d4bc](https://github.com/szTheory/virtuasaturn/commit/5b1d4bc75cb6d8fd7ae14f2b497580beeea3f52f))
* **57-02:** lock original_graphics_game_contract against the build tree ([fd1d122](https://github.com/szTheory/virtuasaturn/commit/fd1d12281298eaf6e86e4ceb80c1da444621438e))
* **57-02:** record the applied CTest parallel rule in the evidence ([fe189d1](https://github.com/szTheory/virtuasaturn/commit/fe189d1571192c87ca219ad8736288f614d23b49))
* **57-03:** bind the audit milestone with failing controls ([7f2b142](https://github.com/szTheory/virtuasaturn/commit/7f2b14296bd34db21275b32d04ea55b0d029a3fd))
* **57-03:** bind the owner record's manifest digest as a whole token ([5642efe](https://github.com/szTheory/virtuasaturn/commit/5642efe2eafb02b55f6e2852abb1cd3d71bc3258))
* **57-03:** wire both release-gate bindings through release.sh ([4c1834d](https://github.com/szTheory/virtuasaturn/commit/4c1834d6076d92e714c26cbb8505d12fd772f9ad))
* **58-02:** append profile 11 identity and move unknown-id literals to 12 ([d196b0e](https://github.com/szTheory/virtuasaturn/commit/d196b0e6cbbce5411cfebfece5a13a71a222fd7b))
* **58-02:** join profile 11 to the shared predicates and vector-9 gate ([2f8dcae](https://github.com/szTheory/virtuasaturn/commit/2f8dcae6c8b719822284535b89b720edf9038cda))
* **58-03:** admit profile 11 to --frame and refuse profile 12 ([efd9340](https://github.com/szTheory/virtuasaturn/commit/efd934016ff2d46d2854ea425799e8362d0ca0b9))
* **59-01:** admit the NBG1 registers and scope the dual-plane PRINA word ([59dd25c](https://github.com/szTheory/virtuasaturn/commit/59dd25ce79dbb6305a56ff644350225d759c275e))
* **59-01:** parameterize the plane render and add the NBG1 marked entry ([7dc56c9](https://github.com/szTheory/virtuasaturn/commit/7dc56c981a20c9598d46a116d8890f9b52e87c6f))
* **59-01:** pre-render NBG1 and compose Sprite &gt; NBG0 &gt; NBG1 ([902ce86](https://github.com/szTheory/virtuasaturn/commit/902ce864e9bf94ed5c85365da9d2940666fc133e))
* **59-02:** pin the scoped PRINA exception and preserve profiles 8/9 ([e485ecc](https://github.com/szTheory/virtuasaturn/commit/e485eccfca804e7b92cccb42b2aa7dfddeb0c9af))
* **59-02:** prove the three-layer pick and the PRINA field split ([4e92aae](https://github.com/szTheory/virtuasaturn/commit/4e92aae040eb2fc4e946d166029aa1ffd9b026d0))
* **59-03:** document the implemented profile-11 dual plane ([2d3796c](https://github.com/szTheory/virtuasaturn/commit/2d3796cd5208f91ef4fd3b10220f7640b0ff78a6))
* **59-03:** record the Phase 59 qualification delta ([7ffffd7](https://github.com/szTheory/virtuasaturn/commit/7ffffd742123e86fd73b73641ad5aae60b485e7c))
* **59-03:** record the profile-11 dual-plane frame digest ([6aff82a](https://github.com/szTheory/virtuasaturn/commit/6aff82a9664a10d24f2b5388430f3c1babd2838f))
* **60-01:** assemble the original dual-plane guest and capture its seven frames ([cdaff14](https://github.com/szTheory/virtuasaturn/commit/cdaff146f2dc6b60d03510be1f3d82eb31350958))
* **60-01:** bound the NBG1 proof with admission and digest controls ([9e5bd6f](https://github.com/szTheory/virtuasaturn/commit/9e5bd6fc7d1a9dc4c45c70bac20672e3ce5404d0))
* **60-02:** add the independent dual-plane NBG1 oracle and its vectors ([c5d7883](https://github.com/szTheory/virtuasaturn/commit/c5d7883cf77c98adb4cf7daea27b130a6a2c849f))
* **60-02:** cross-check every guest capture against the NBG1 oracle ([32648f7](https://github.com/szTheory/virtuasaturn/commit/32648f7e463264497c579645a5a2529df2e4bc37))
* **60-03:** kill each named NBG1 rule with a twelve-mutant ladder ([6ec1f4c](https://github.com/szTheory/virtuasaturn/commit/6ec1f4cbc5733107853041541454f828d2e1a28c))
* **60-03:** own the NBG1 map-base rule with a TAP case ([fb6b49c](https://github.com/szTheory/virtuasaturn/commit/fb6b49c8cfe12148d89f91b57cde30852486ef77))
* **60-04:** tie the profile-11 PPM to the dual-plane oracle digest ([3c89827](https://github.com/szTheory/virtuasaturn/commit/3c8982706e277d871c862f04923d98a7752e68c1))
* **60-04:** wire the NBG1 fixture into the frame artifact test ([c98bdc2](https://github.com/szTheory/virtuasaturn/commit/c98bdc28c1cc600a2a1e7d1e97c7af21f1edd2b5))
* **60-05:** gate the Phase 60 delta and remove the NBG1 proof deferral ([3d8b620](https://github.com/szTheory/virtuasaturn/commit/3d8b62059b5cbf35b479e8574396a159fe519772))
* **60-05:** measure the ladder and sanitize budgets and finalize the ladder timeout ([18b0df4](https://github.com/szTheory/virtuasaturn/commit/18b0df48ba5dd4924fb241807847c830973d5cca))
* **60-05:** register the NBG1 proof CTests, move the headless count to 71 and record the delta ([8dae974](https://github.com/szTheory/virtuasaturn/commit/8dae974cd88d500aa5c76423f4c043eb066f75e3))
* **61-01:** admit profile 11 through the libretro selector ([2355b2e](https://github.com/szTheory/virtuasaturn/commit/2355b2eafa662cbbca772f16392d0e704cf6e4fe))
* **61-02:** ship the authored profile-11 dual-plane demo ([10f7cf9](https://github.com/szTheory/virtuasaturn/commit/10f7cf9a1efcc210a6eb76e311cba1eb34d14bd4))
* **61-03:** add the dual-plane demo as the eleventh tarball member ([ef33bc0](https://github.com/szTheory/virtuasaturn/commit/ef33bc08d1a2508ca8ecab518384f0e0aea3c8b2))
* **61-03:** move the version identity to 0.2.0 and v1.12 ([f486018](https://github.com/szTheory/virtuasaturn/commit/f48601895d1d75c2b680f4b7405c0d35e474c44e))


### Bug Fixes

* **56:** harden the release gate and correct public docs after v0.1.0 ([f94cb05](https://github.com/szTheory/virtuasaturn/commit/f94cb056af6a4c8897c5f3d4440d10e3119ce9d0))
* **57:** CR-01 parse block-style covered_files and reject non-string entries ([4427031](https://github.com/szTheory/virtuasaturn/commit/4427031ec90924c38a71596b70d1260b16e42f2e))
* **57:** harden the declaration parser against comments and key mentions ([8a8b694](https://github.com/szTheory/virtuasaturn/commit/8a8b6947e02df8cd61c23cd7ba5361b19856aed6))
* **57:** re-pin the headless usage citations by content ([8a9d1cb](https://github.com/szTheory/virtuasaturn/commit/8a9d1cbed4531b002933d2401a3a53e547a95ee4))
* **57:** WR-01 keep child timeouts under the 10 s CTest budget ([a6db1a0](https://github.com/szTheory/virtuasaturn/commit/a6db1a0a74530f5c50da21e767dd9ee559f55029))
* **57:** WR-02 assert --manifest in the owner-record wiring ([a9d6b4c](https://github.com/szTheory/virtuasaturn/commit/a9d6b4cf3ddd4f9e59f6f9c07fa31617614291bf))
* **58:** correct stale routing comments, citations and public-artifact coverage ([179457a](https://github.com/szTheory/virtuasaturn/commit/179457a2d29078edde24043e7a1479dcc33bbde2))
* **58:** re-pin the PRINA exception citation after the profile-11 insert ([d88d820](https://github.com/szTheory/virtuasaturn/commit/d88d8206ae2e5dc67749637a2d7d266e0eebffe6))
* **59:** keep the pinned bitmap tuple out of the display-conflict refusal ([e10f813](https://github.com/szTheory/virtuasaturn/commit/e10f813b2f56007ed871f8672fa5de76c300c55d))
* **60:** IN-02 record the unchanged installed-copy budget ([ffe4c10](https://github.com/szTheory/virtuasaturn/commit/ffe4c1044411fd3df045f0a9c9766a5992fc4a24))
* **60:** IN-03 correct the marked opaque-black claim ([a5ba860](https://github.com/szTheory/virtuasaturn/commit/a5ba860ba05f5e3c3bb52642fee49a9101edcf00))
* **60:** IN-04 include profile 10 in the whole-word PRINA rule ([200b1d4](https://github.com/szTheory/virtuasaturn/commit/200b1d4e7847a677363c7f8bad1794d1dbf540b2))
* **60:** IN-05 add dump_json to the oracle INTERFACE ([29fbc36](https://github.com/szTheory/virtuasaturn/commit/29fbc364f6b937628ffd5b7a969614b2d6469f46))
* **60:** WR-02 correct the ladder-bound wording ([c0ceb75](https://github.com/szTheory/virtuasaturn/commit/c0ceb75a6dbae437aff78ec6d811b1e551b5c603))
* **60:** WR-03 add an N1ON-only BGON 0x0002 TAP case ([61d1e07](https://github.com/szTheory/virtuasaturn/commit/61d1e074f15ffe108d7fc900ee3ce30f5991bb45))
* **60:** WR-04 record the headless-only ladder residual ([9d63d25](https://github.com/szTheory/virtuasaturn/commit/9d63d25a3e2b3aeef68eb0c6dfd4a6d9245f35d9))
* **61:** IN-01 list dual-plane-demo.vsimg in the bundled demos ([80c9be9](https://github.com/szTheory/virtuasaturn/commit/80c9be9f6892ef225d95bd5d722898954721ac1d))
* **61:** IN-02 update stale profile-range comments in libretro.c ([5cee3af](https://github.com/szTheory/virtuasaturn/commit/5cee3af7cb52755292fa9755b6195c2ef595fd1c))
* **61:** IN-04 describe the controls per shipped demo ([1583c87](https://github.com/szTheory/virtuasaturn/commit/1583c878780311ad81ec5ed0ee9b8b85d319a1bd))
* **61:** WR-01 name the profile-11 dual-plane route in shipped docs ([9da92ad](https://github.com/szTheory/virtuasaturn/commit/9da92ad0f205379a3fdcf455c7a15336174c6698))
* **61:** WR-02 call v0.2.0 the v0.2.0 public preview ([4c8fedc](https://github.com/szTheory/virtuasaturn/commit/4c8fedcae087c42beed57215ddfc3f911ebdb47f))
* **61:** WR-03 run the dual-plane admission self-test in release --check ([d500b2e](https://github.com/szTheory/virtuasaturn/commit/d500b2e754cdbac60501e7d6a9f1ef4d76db6c61))
* **61:** WR-04 report the executed admission self-tests ([317de91](https://github.com/szTheory/virtuasaturn/commit/317de9189c130c182f493171ffc9adece9b42f5f))
* **gate:** refuse sanitize under load and skip the planning brake without .planning/ ([8a6f8e0](https://github.com/szTheory/virtuasaturn/commit/8a6f8e0aeb6379cd6281df0c2069928378957da4))


### Continuous Integration

* set release-please to produce v0.2.0 as the first automated release ([d7a1363](https://github.com/szTheory/virtuasaturn/commit/d7a1363ff9a72b49683009e910217e550152db66))
