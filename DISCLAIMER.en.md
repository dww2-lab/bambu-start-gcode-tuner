# Disclaimer, Risk Notice and Terms of Use
## 免责声明、风险告知与使用条款（English translation — the Chinese original prevails）

---

### Document Information

| Item | Content |
|---|---|
| Document version | **v2.0** (v1.0 initial release, first published 2026-12-07) |
| Effective date | 2026-12-07 |
| Applies to | This repository `bambu-start-gcode-tuner` and all of its derivatives |
| Maintainer | dww2-lab (https://github.com/dww2-lab) |
| Language | This English translation is provided for convenience; **the Chinese version (DISCLAIMER.md) is the sole authoritative text**. In case of any conflict or ambiguity, the Chinese version prevails. |
| Length | This is a long document. If you intend to use this project, set aside enough time to read it in full. |

---

## 0. What This Document Is

**These are the terms of use — not advice, and not boilerplate you may skip.**

This project is provided **free of charge**, but free of charge does not mean free of risk, nor unconditional. The **sole condition** on which the maintainer provides this project is that you use it with full knowledge of, and voluntary acceptance of, all risks. If you do not accept any part of this document, the **only action you are permitted to take** is to immediately stop using the project and delete it together with all copies.

This document is also a **risk disclosure**. It attempts to describe, as concretely as possible, "what could happen", because the maintainer cannot foresee your specific environment, printer model, filament, usage habits, or jurisdiction. What it can do is exhaustively list the categories of risk; the rest is for you to judge.

**Pay particular attention to Section 5 and Section 9**: the former lists the specific consequences you may suffer; the latter explains how liability is allocated.

---

## 1. Definitions

To avoid ambiguity, the following terms in this document have these meanings:

1.1 **"This project"**: all content in and around this repository, including but not limited to source-code patches (`patches/`), added source files, build scripts, the installer, documentation, diagrams, comments, commit history, technical replies in Issues and discussions, and any artifacts compiled, derived, or packaged from the foregoing.

1.2 **"Maintainer"**: the originator, maintainers, code contributors, documentation writers, Issue responders, and anyone else who participates in this project in any form. All such persons are collectively referred to as "the maintainer" under this document, and the liability limitations apply to **each individual**.

1.3 **"Software" or "Artifacts"**: the DLL, executables, installers, scripts, and patch files produced by this project, together with any intermediate or derivative versions.

1.4 **"You" or "User"**: any natural person, legal entity, or organization that in any way accesses, downloads, clones, copies, forks, reads, compiles, installs, runs, distributes, forwards, or installs this project on behalf of another. **When an entity or organization uses this project, the acts of all its personnel are deemed acts of that organization, and that organization bears all responsibility.**

1.5 **"Equipment"**: the 3D printer on which you run the software modified by this project, and its attached parts, including but not limited to the main unit, toolhead/hotend, nozzle, heatbed, build plate, feeder, AMS/multi-color system, fans, sensors, mainboard, power supply, cables, enclosure, support structures, and any computers and network devices connected to them.

1.6 **"Modification"**: this project's commented-out rewriting of the `machine_start_gcode` field in the machine preset file (wrapped in `;@@CAP-OFF` / `;@@CAP-END` markers), and (optionally) the replacement of the installed `BambuStudio.dll`.

1.7 **"Third party"**: any party other than you and the maintainer, including but not limited to the equipment manufacturer, software copyright holders, your customers, your employer, your family members, your colleagues, platform operators, and regulators.

---

## 2. Unofficial, and Not Affiliated with the Equipment Manufacturer

2.1 This project is an **unofficial third-party modification** of [Bambu Studio](https://github.com/bambulab/BambuStudio).

2.2 This project has **no affiliation, cooperation, authorization, delegation, sponsorship, endorsement, certification, support, or agency relationship of any kind** with Bambu Lab, its parent company, subsidiaries, affiliates, distributors, agents, or service providers. The maintainer does not represent any of the foregoing parties and has no authority to make any commitment on their behalf.

2.3 Names, logos, and icons such as "Bambu Lab", "Bambu Studio", "A1", "A1 mini", and "AMS" are trademarks or registered trademarks of their respective owners. This project uses them only to the extent necessary to **objectively describe what it applies to**, claims no trademark rights, and grants you or any third party no right to use those names or marks.

2.4 This project is **not** an official version of Bambu Studio, is **not** firmware, is **not** a product, service, plugin, or accessory of the equipment manufacturer, and has **not** been reviewed or endorsed by it in any form.

2.5 For any problems arising from the use of this project, **do not seek support from the equipment manufacturer**. The manufacturer is fully entitled to refuse technical support, refuse warranty, refuse returns or exchanges, or restrict accounts or cloud-service features on the grounds that "the software has been modified". That is the manufacturer's legitimate right; the maintainer bears no responsibility for it and has no obligation to help you restore any such rights.

2.6 You must not imply in any way that this project is affiliated with the equipment manufacturer, must not use the manufacturer's name or marks as a product name or source identifier in any derivative of this project, and must not mislead others into believing that what you distribute is an official version.

---

## 3. Boundary of License and Trademarks

3.1 This project is licensed under the **GNU Affero General Public License v3.0 (AGPL-3.0)**; the full text is in `LICENSE` at the repository root.

3.2 What AGPL-3.0 grants you is a **copyright** license (to copy, modify, distribute). It does **not** include trademark rights, patent rights, goodwill, or any other rights. Article 7(e) of AGPL-3.0 expressly excludes trademarks from the grant.

3.3 If you distribute binaries or modified versions of this project, you **must** also provide the complete, accessible corresponding source code, retain all copyright and license notices, and license your modifications under AGPL-3.0. **This is not advice — it is a condition of the license.** Violating it makes your distribution an infringement, and the maintainer bears no responsibility for it — that responsibility falls entirely on you.

3.4 The license covers only the parts of this project whose copyright the author holds. Upstream Bambu Studio code remains under its own license (also AGPL-3.0), and its copyright belongs to its original authors.

---

## 4. No Warranty (Itemized Disclaimer)

This project is provided **"AS IS"** and **"AS AVAILABLE"**, **with no warranty, guarantee, promise, or condition of any kind, express or implied**.

To the maximum extent permitted by applicable law, the maintainer **expressly disclaims** all of the following warranties, whether arising from law, custom, course of dealing, or oral/written statements:

4.1 Warranty of **merchantability**;

4.2 Warranty of **fitness for a particular purpose**;

4.3 Warranty of **title** and **non-infringement**;

4.4 Warranty of **accuracy, completeness, or timeliness** — any technical description in documentation, comments, or Issue replies may become outdated due to official version updates, model differences, or environment differences, or may have been inaccurate from the start;

4.5 Warranty of being **defect-free, error-free, or omission-free**;

4.6 Warranty of being **free of viruses, malicious code, backdoors, or tracking** (although the maintainer commits that code they themselves committed contains none of these, no guarantee can be made about copies redistributed by third parties);

4.7 Warranty of **uninterrupted or continuous operation**;

4.8 Warranty of **compatibility** — no guarantee of compatibility with any specific version of Bambu Studio, firmware, printer model, operating system, filament, slicer settings, or third-party plugins;

4.9 Warranty of **repairability** — no guarantee that defects will be discovered or fixed, and no commitment to any response time or maintenance cadence;

4.10 Warranty that **results will meet expectations** — no guarantee that print results, time savings, or quality after the modification will meet your expectations or the maintainer's documentation;

4.11 Warranty of **quiet enjoyment** — no guarantee that you will be free from third-party claims, platform restrictions, or the manufacturer's technical measures;

4.12 Warranty of **safety** — no guarantee that using this project will not cause equipment damage, data loss, production accidents, or personal injury.

**You understand and agree** that you are not using this project in reliance on any statement by the maintainer, but based on your **independent judgment** and **at your own risk**.

---

## 5. Risks You Expressly Assume (Categorized List)

This section lists specific consequences that using this project may cause. **This list is not exhaustive** — see Section 5.15.

### 5.1 Equipment and Hardware Damage

5.1.1 **Nozzle scratching the build plate**: after bed leveling is disabled, the machine loads the **previously saved** mesh data. If the heatbed, build plate, or nozzle was replaced, disassembled, deformed, contaminated with residue, or if the ambient temperature changed significantly between measurements, the mesh will not match the actual surface. The first layer may print too high (poor adhesion, failed print) or too low (**the nozzle digs through the plate coating, scratches the PEI/PEO plate, and wears the nozzle**).

5.1.2 **Hotend and extrusion system**: using a wrong flow coefficient after disabling flow calibration may cause **under-extrusion** (air printing, poor layer bonding) or over-extrusion (excessive back pressure, filament carbonizing in the hotend, **a clogged hotend**, extruder gear slipping, **filament breakage**).

5.1.3 **Motion system**: abnormal G-code timing, filament piles from a failed first layer, or the nozzle striking printed parts may cause **stepper-motor lost steps, belt tooth skipping, abnormal rail and slider wear, belt slack, or bearing damage**.

5.1.4 **AMS / multi-color system**: first-layer failures or clogs during multi-color printing may cause **filament-change failures, filament tangles, feed-tube clogs, gear damage inside the AMS, or a stuck cutter mechanism**.

5.1.5 **Sensors and mainboard**: in extreme cases (overheating from clogs, abnormal loads), this may trigger **temperature-sensor faults, thermistor damage, or burned-out driver modules on the mainboard**.

5.1.6 **Other parts**: fans, heater cartridges, bed heating films, power modules, screens, cable connectors, and any other components may be damaged by unexpected operating conditions.

### 5.2 Safety and Personal Injury

5.2.1 **Burns**: the hotend operates at up to 250–300 °C and the heatbed above 100 °C. Failed prints, clogs, or abnormal piles may expose hot parts or displace them. **Accidental contact can cause serious burns.**

5.2.2 **Pinching and mechanical injury**: moving parts may move suddenly during automatic operation, calibration, or filament changes. **Fingers, hair, or clothing caught in them can cause crushing or tearing injuries.**

5.2.3 **Electrical risks**: improper installation, replacement, or modification (including but not limited to abnormal behavior from replacing the DLL incorrectly, cable strain, or loose connectors) may in extreme cases cause **short circuits, overheating, or leakage current**.

5.2.4 **Fire risk**: 3D printing itself carries fire risk. Long unattended prints, filament piles, and overheating from clogs may cause smoking or fire. **This project's modifications do not reduce that risk and may increase it by affecting first-layer success or clog detection, directly or indirectly.** You must operate the equipment in an attended environment with smoke alarms and fire-extinguishing equipment available.

5.2.5 **Hazardous gases and particles**: molten plastic releases **VOCs and ultrafine particles (UFP)**. ABS, ASA, PC, and similar materials are especially notable. Long use in enclosed spaces may cause **respiratory irritation, headaches, or allergic reactions**. This project does not change this inherent property.

5.2.6 **Noise and vibration**: abnormal operating conditions may increase noise and vibration; long-term exposure may affect hearing and the living environment.

### 5.3 Fire, Property, and Environmental Damage

5.3.1 Overheating or fire caused by failed prints may result in **destroyed equipment, damage to desks/furniture/walls, house fires, and damage to neighboring property**.

5.3.2 Dripping molten plastic, filament debris, and dust may contaminate **floors, desks, carpets, and ventilation systems**.

5.3.3 If the equipment is located in **commercial premises, schools, laboratories, shared spaces, or rented housing**, the consequences of an accident may extend to third-party property and public safety, and may trigger liability under **fire, safety, and lease** terms.

### 5.4 Material, Filament, and Cost

5.4.1 **Filament waste**: failed prints consume the filament already used, which in most cases cannot be recovered.

5.4.2 **Time loss**: prints run from tens of minutes to days; failure means that time is entirely lost and subsequent scheduling may be delayed.

5.4.3 **Depreciation and repair costs**: the cost of replacing nozzles, build plates, hotends, AMS parts, or mainboards is borne by you.

5.4.4 **Electricity, filament, spare parts, logistics, lost work time** and all other direct and indirect costs are borne by you.

### 5.5 Print Quality and Results

5.5.1 Disabling flow calibration may cause **dimensional deviations, rough surfaces, stringing, reduced interlayer strength, supports that are hard to remove, and failed assembly tolerances**.

5.5.2 Disabling bed leveling may cause **poor first-layer adhesion, warping, detachment from the plate, and uneven bottoms**.

5.5.3 Disabling the startup vibration check skips the excitation sweep before each print; the machine keeps using the **vibration compensation parameters saved from the last calibration**. If the printer was recently **moved, bumped, or had its belt tension changed**, the resonance characteristics have changed, which may cause **heavier ringing (surface ripples) and worse corner quality**; on a machine that has never run a full calibration, disabling this item means **vibration compensation data is permanently missing**.

5.5.4 These quality changes may cause **functional parts to fail** (load-bearing parts breaking, seals leaking, assemblies not fitting), which may trigger downstream losses (see 5.10).

### 5.6 Data, Configuration, and Files

5.6.1 **Machine presets are rewritten**: this project modifies the machine preset file of the currently selected printer (a JSON under `%APPDATA%\BambuStudio\system\BBL\machine\`). The rewrite uses exact string replacement and creates a `.capbak` backup before the first rewrite, but **any software may contain undiscovered defects**; in extreme cases the file may be damaged, causing preset-library load failures or abnormal application startup.

5.6.2 **Presets overwritten by the official software**: system presets are copies the software releases from its installation directory. On official updates, "restore defaults", account switching, or reinstallation, your written markers may be **silently wiped**, returning switch states to factory values **without any notice**.

5.6.3 **A backup is not completeness**: `.capbak` covers only the single preset file that was rewritten. It does **not** cover your project files, slicer configurations, filament configurations, account data, cloud-synced content, or files on SD/USB media.

5.6.4 **Data loss**: before replacing the DLL, the installer may need to terminate the running application (if you choose that option); **unsaved projects and unexported slicer output will be lost**.

5.6.5 **Irrecoverability**: some damage — especially hardware damage, deleted cloud content, and overwritten files — is **irrecoverable**.

### 5.7 Software, System, and Compatibility

5.7.1 **Startup failure**: the DLL is strictly bound to the host application (export tables, memory layout, internal ABI). **If versions do not match exactly, the replaced application may crash at startup, show a white screen, flash-crash, report "entry point not found", or fail to reach the main UI.**

5.7.2 **Malfunction**: even if it starts, the replaced application may exhibit **abnormal slicer output, broken UI, print settings that do not take effect, failed job submissions, or cloud communication errors**.

5.7.3 **Updates overwrite the modification**: automatic or manual application updates rewrite the DLL, **silently disabling this project's modification without any error**. You must recompile and reinstall for the new version.

5.7.4 **Security-software interception**: replacing a DLL inside the protected `C:\Program Files` directory is a sensitive operation and **may be blocked, quarantined, alerted on, or reported by Windows Defender, third-party antivirus, EDR, or corporate endpoint policies**. You must judge whether your environment permits such operations; performing them on managed devices may **violate your employment contract, school rules, or organizational security policies**.

5.7.5 **System instability**: combinations with other plugins, modified components, drivers, input methods, or display-scaling settings may conflict, causing **crashes, stutters, or abnormal resource usage**.

5.7.6 **Incomplete uninstallation**: this project provides no full uninstaller. Restoring depends on the backup you saved; if the backup is lost or damaged, you may need to **reinstall the official software** to recover.

### 5.8 Warranty, Service, Accounts, and Cloud Services

5.8.1 **Warranty voided**: the manufacturer may **refuse warranty, returns, or free repair** because the software was modified.

5.8.2 **Support refused**: official customer service may refuse any assistance for a modified installation.

5.8.3 **Account and cloud-service restrictions**: in extreme cases (e.g., the manufacturer classifies the client as abnormal), you may experience **login failures, unavailable cloud printing, broken remote monitoring, restricted firmware updates, or even account restrictions**.

5.8.4 **Terms-of-service risk**: using this project may be deemed a **violation of the manufacturer's user agreement or terms of service**. The validity, scope, and consequences of those terms are determined by the manufacturer and its legal counsel; **the maintainer makes no judgment or guarantee about them**.

### 5.9 Legal, Regulatory, and Compliance

5.9.1 Whether modifying, compiling, distributing, or using this kind of software is lawful in your country or region is **for you to determine, at your own responsibility**. This project **does not constitute legal advice**.

5.9.2 You may need to comply with: **copyright law, trademark law, unfair-competition law, consumer-protection law, product-quality law, work-safety law, fire regulations, occupational-health regulations, export-control and sanctions regulations, and your organization's internal rules**.

5.9.3 If you use the modified equipment for **production, sales, contract manufacturing, rental, education, healthcare, or public services**, additional obligations such as **product liability, work safety, and industry licensing** may apply.

5.9.4 Anti-circumvention: this project does not involve bypassing technical protection measures or cracking encryption, but you **must not** use it for such purposes or combine it with cracking tools.

5.9.5 Export control: you must not export, re-export, or transfer this project to sanctioned countries/regions or sanctioned parties, or use it in controlled WMD, missile, nuclear, or biological/chemical applications.

### 5.10 Business, Financial, and Contractual

5.10.1 **Lost profits**: direct profit loss, order breaches, customer claims, platform penalties, and reputational damage caused by failed prints, delivery delays, or reduced capacity.

5.10.2 **Substitution costs**: the cost of buying spare parts, outsourcing machining, expedited shipping, or temporarily renting equipment to resume production.

5.10.3 **Contractual liability**: if you fulfill supply contracts with third parties using this equipment, quality non-conformity or late delivery caused by the modification may constitute breach.

5.10.4 **Opportunity cost**: time and business opportunities lost to troubleshooting, repair, and waiting for parts.

5.10.5 **Insurance**: your property/liability insurance may **not cover** accidents caused by self-modified software; insurers may deny claims. Confirm with your insurer yourself.

### 5.11 Third Parties and Supply Chain

5.11.1 If you obtain binaries claimed to be from this project through channels **other than this repository**, their **origin, integrity, and safety cannot be guaranteed by the maintainer**. Third parties may inject malicious code, backdoors, miners, or data-theft modules.

5.11.2 Supply-chain risks include but are not limited to: **tampered installers, replaced DLLs, injected scripts, forged release pages, and counterfeit repositories**.

5.11.3 **All liability** arising from third-party distribution, repackaging, or commercial resale **is borne by that third party**; the maintainer bears no joint liability and has no obligation to authenticate copies.

5.11.4 **External links** you access from this project's documentation are the responsibility of those third parties; the maintainer provides no warranty for them.

### 5.12 Environment, Property, and Public Safety

See 5.3. In addition:

5.12.1 **Odors, noise, dust, and light pollution** from printing may affect neighbor relations and trigger complaints or administrative penalties.

5.12.2 If the equipment is in **rented property**, the modification may violate equipment-use clauses in the lease.

### 5.13 Intangible Losses

5.13.1 **Reputation and goodwill**: damage to reputation caused by failed deliveries, quality incidents, or public accidents.

5.13.2 **Data and intellectual property**: loss or leakage of design files, models, or customer materials.

5.13.3 **Mental distress and peace of mind**: stress caused by accidents, disputes, or litigation (to the extent permitted by applicable law).

5.13.4 **Disappointed expectations**: this project failed to achieve the effect you expected, did not save the time you expected, or did not improve quality as you expected.

### 5.14 Time and Opportunity

5.14.1 Time consumed by compiling, installing, debugging, verifying, and troubleshooting.

5.14.2 Capacity lost while waiting for firmware/software updates, spare parts, or repairs.

5.14.3 Opportunity costs of alternatives forgone because of this project.

### 5.15 Risks Not Listed

**The above list is not exhaustive.** Any **direct, indirect, incidental, consequential, special, punitive, or exemplary** consequences not expressly listed in Section 5 but arising from use of or inability to use this project are **likewise borne by you**, with liability allocated under Section 9.

You expressly agree that **the maintainer cannot foresee all of your usage scenarios**, and therefore "I was not warned" is not a basis for holding the maintainer liable.

---

## 6. Concrete Technical Consequences of the Modifications

This section explains what each switch and the DLL replacement actually do, so you can decide whether to accept them.

6.1 **Disabling "Flow Calibration"**: the automatic K-value measurement via `M983` / `M984` no longer runs. Printing uses the flow coefficient already saved on the machine, or the result from the previous spool. **When switching filament — especially third-party filament — flow deviation may be significant.**

6.2 **Disabling "Bed Leveling"**: the re-measurement via `G29 A1 ... M500` no longer runs. The subsequent `G29.2 S1` still loads the **previously saved** mesh, so this is **not "blind printing without leveling"** — but the mesh may not match the actual current surface. See risk 5.1.1.

6.3 **Disabling "Startup Vibration Check"**: only the `M970` / `M974` excitation sweep lines are commented out (the source of the loud shaking before each print); **`M975` is not touched** — vibration compensation during printing stays enabled and uses the parameters saved from the last calibration. Consequences: see 5.5.3.

6.4 **Skipped sections are only commented out**, not deleted. Block-level sections are bounded by `;@@CAP-OFF <name>` / `;@@CAP-END <name>` markers; the vibration check uses an inline `;@@CAP-OFF gcode_vibration_check;` line prefix. Everything is restored line-by-line when re-enabled. In theory restoration is lossless, but **it cannot be ruled out that in extreme cases the markers are damaged and restoration is incomplete**.

6.5 **DLL replacement**: the `BambuStudio.dll` built by this project overwrites the official file. This operation **only affects UI and local logic** and does not change algorithms outside the slicing engine, but **the version must match exactly** — otherwise see 5.7.1.

6.6 **Cloud printing restriction (error -26)**: after the DLL is replaced, the signature check performed by Bambu's **closed-source network plugin** (`bambu_networking.dll`) on the host will fail, and **sending prints via your Bambu account will be rejected** ("software is not signed", error code -26). This is Bambu's anti-tampering mechanism; this project does **not** bypass or circumvent it. Slice export / SD / USB printing is unaffected; LAN-mode printing is expected to be unaffected (not exhaustively tested); the workflow "flip switches → restore official DLL → print via cloud" is unaffected — switch changes live in the machine preset and keep working after the restore. If you rely on cloud printing, evaluate whether this limitation is acceptable before using this tool.

6.7 **Scope of modification**: only the start-G-code field of the machine preset of the **currently selected printer** is rewritten. Other printer presets, filament presets, process presets, slicer settings, and firmware are **not affected**.

---

## 7. Your Obligations

By using this project, you confirm and undertake the following obligations:

7.1 **Back up by yourself**. At minimum, back up the entire `%APPDATA%\BambuStudio` directory, the `BambuStudio.dll` to be replaced, and the machine preset file of the printer you are using. Store backups on **media other than this machine**.

7.2 **Verify versions by yourself**. Before replacing the DLL, confirm the version number matches the source branch exactly; check the version in the application under "Help → About".

7.3 **Verify by yourself**. After the first modification, validate the first layer and extrusion with a **small, cheap, short** test print before running real jobs. **The first print must be attended.**

7.4 **Ensure compliance by yourself**. Confirm that your jurisdiction and organization allow such operations, and that you are not violating employment contracts, school rules, lease agreements, or terms of service.

7.5 **Fulfill license obligations**. When redistributing, comply with AGPL-3.0 and provide the complete corresponding source code.

7.6 **Do not use for high-risk purposes**. See Section 8.

7.7 **Have full legal capacity**. If you do not (as a minor or a person with limited capacity), a guardian must read this document and consent on your behalf, and the guardian bears all responsibility.

7.8 **Comply with export-control and sanctions laws**.

7.9 **Decide for yourself whether to continue**. At any point, if you judge the risks unacceptable, **immediately stop using and delete this project**. This right is available to you at any time and requires no reason.

---

## 8. Prohibited Uses

It is **strictly prohibited** to use this project for any of the following purposes. Violators bear all consequences themselves, and the maintainer bears no responsibility:

8.1 Medical devices, life-support systems, implanted devices, diagnostic equipment;

8.2 **Safety-critical parts** or control systems for aviation, aerospace, rail, marine, or motor vehicles;

8.3 Nuclear facilities, nuclear materials, radioactive environments;

8.4 Weapons, ammunition, explosives, regulated devices;

8.5 Biochemical agents, hazardous-chemical containers, pressure equipment;

8.6 Any setting where **failure could cause personal injury, major property loss, or environmental disaster**;

8.7 Evading legal oversight, infringing others' rights, fraud, forgery;

8.8 Circumventing technical protection measures, cracking encryption, infringing copyright;

8.9 Violating export-control or sanctions laws;

8.10 Infringing others' intellectual property or trade secrets.

---

## 9. Limitation of Liability and Disclaimer

**This section is the core of this document. Read it in full.**

9.1 To the **maximum extent permitted by applicable law**, the maintainer accepts **no liability whatsoever** for all damages, losses, costs, and expenses you incur from using, misusing, or being unable to use this project, or from any act, omission, statement, document, or reply related to this project — whether based on contract, tort (including negligence), strict liability, product liability, warranty, unjust enrichment, or any other legal theory.

9.2 The foregoing disclaimer **expressly includes**:

- Direct losses (equipment damage, material waste, data loss, repair costs)
- Indirect losses (profits, revenue, business, opportunities, capacity)
- Incidental losses (replacement-equipment rental, outsourced machining, expedited shipping, travel)
- Consequential losses (order breaches, customer claims, platform penalties, contractual fines)
- Special and punitive/exemplary damages
- Loss of goodwill, reputation, opportunities, and peace of mind
- Any claims brought against you by third parties
- Costs arising from being unable to obtain official support, warranty, or service
- Repeat-work costs arising when software updates disable the modification

9.3 The maintainer does **not** bear "cost of cover": you are not entitled to demand substitute solutions, substitute services, or any form of compensation from the maintainer because of this project.

9.4 The foregoing disclaimers apply **even if the maintainer has been advised** of the possibility of such damages, and even where that possibility is expressly listed in this document (e.g., Section 5). **"You were warned" is precisely one of the bases on which the disclaimers in this section stand.**

9.5 To the extent permitted by applicable law, the foregoing disclaimers **also apply to the maintainer's negligence (including ordinary negligence)**. They do **not** apply to intent or gross negligence — see 9.7.

9.6 **Liability cap**: this project is provided **free of charge**. The consideration you paid the maintainer for using it is **zero**. Under all circumstances, the maintainer's aggregate total liability for all damages shall not exceed the consideration you actually paid (**i.e., zero**). This cap equally applies to the sum of all damage categories listed in 9.2.

9.7 **Legal boundary (the non-excludable part)**: this section does not exclude or limit liability that **cannot be excluded or limited** under applicable law. In the People's Republic of China, this principally includes:

- Property damage caused by **intent or gross negligence** (Article 506(2) of the Civil Code)
- Clauses exempting liability for **personal injury** are void (Article 506(1) of the Civil Code)
- Clauses in standard terms that **unreasonably exempt or reduce the drafter's liability, increase the other party's liability, or restrict the other party's main rights** are void (Article 497 of the Civil Code)
- Failure to **draw attention to or explain** terms materially affecting the other party (Article 496 of the Civil Code)
- **Statutory consumer rights** under the Law on the Protection of Consumer Rights and Interests

**The maintainer states proactively**: the purpose of this document is not, and must not be interpreted as, evasion of the foregoing statutory liabilities; in other jurisdictions, mandatory local law prevails likewise. If any provision is found invalid, only that provision fails and the rest remain in force (see Section 18).

9.8 **This is a disclaimer — not liability insurance, and not legal advice.** It reduces the legal basis for claims against the maintainer; it **cannot make the risks disappear, cannot prevent anyone from suing, cannot replace insurance, and cannot replace your own caution**.

9.9 **Limitation period**: to the extent permitted by applicable law, any claim you have arising from this project must be notified to the maintainer **in writing within 30 days** of the date you knew or should have known of the damage; failure to notify in time is deemed waiver of the claim (except where mandatory law provides otherwise).

9.10 **Failure of essential purpose**: if any remedy under this section is found not to have achieved its essential purpose, the foregoing disclaimers and liability limitations **nevertheless remain in effect**.

---

## 10. Indemnification

10.1 If your use, distribution, modification, or combination of this project causes any **third party** (including but not limited to the equipment manufacturer, your customers, your employer, your family members, regulators, or platform operators) to bring **claims, lawsuits, arbitrations, administrative investigations, platform complaints, or warning letters** against the maintainer, you shall:

- **Fully indemnify** the maintainer for all costs and losses incurred, including **attorney fees, notarization fees, appraisal fees, court costs, travel costs, settlement amounts, judgment amounts, fines, and reasonable internal handling costs**;
- **Participate in the defense** at the maintainer's request and provide all reasonable assistance;
- **Not** reach any settlement adverse to the maintainer without the maintainer's written consent.

10.2 The maintainer may choose its own counsel, decide its own defense strategy, and may, upon reasonable notice, **transfer the defense to you**.

10.3 This section **survives** your cessation of use of this project.

---

## 11. Acceptance and Effectiveness

11.1 Any of the following acts constitutes your **complete reading, understanding, and voluntary acceptance** of this entire document:

- Downloading, cloning, forking, or copying this repository or any part of it;
- Reading, compiling, or building this project;
- Running the installer, scripts, or any artifact;
- **Clicking "Agree and Continue"** in the installer, or **checking the consent checkbox**;
- Forwarding, sending, or installing this project or its artifacts for any third party;
- Continuing to use this project after installation (including after revisions — see Section 17).

11.2 The installer **forces you to scroll to the end of this document and check the consent box** before continuing. The purpose of that interaction is to ensure you have the opportunity to read Section 5 and Section 9; it does **not** constitute an admission that the maintainer has individually explained any specific risk, and it does not reduce your own obligation to read the entire content.

11.3 If you **do not accept** any part of this document, the **only action you are permitted to take** is: immediately stop using it, delete this project and all copies, and (if installed) restore the official version.

11.4 The local consent log recorded by the installer (if present) may serve as **prima facie evidence** of your acceptance, but it does not affect this document taking effect through the other means in 11.1 even if you never clicked agree.

---

## 12. No Agency, No Representation, No Endorsement

12.1 The maintainer has no authority to make commitments on behalf of the equipment manufacturer, platforms, your employer, or any third party.

12.2 Any reply by the maintainer in Issues, discussions, emails, or private messages is a **personal technical opinion** — not a commitment to any specific result, not a warranty, and not legal or professional advice.

12.3 Statements by any third party (including contributors to this project) do not represent the maintainer's position.

---

## 13. Not Professional Advice

Nothing in this project's documentation (including `docs/mechanism.md`, `docs/build-windows.md`, the README, and the installer's text) constitutes legal, safety, mechanical, electrical, materials, fire-safety, occupational-health, or any other professional advice.

The documentation describes the maintainer's observations under **specific versions, specific models, and specific environments**, and **may become outdated with official updates or may simply not hold in your environment**.

For decisions involving equipment safety, electrical work, fire safety, or personal safety, consult **qualified professionals**.

---

## 14. Third-Party Content and External Links

14.1 This project may reference or link to third-party websites, repositories, tools, and documentation. Their content, availability, and safety are the responsibility of those third parties.

14.2 A reference is not an endorsement. The maintainer makes no guarantee of the accuracy, legality, or currency of third-party content.

14.3 You access external links at your own risk.

---

## 15. Distribution Policy

15.1 This repository provides **only source patches and the installer's own source code**; it does **not** provide prebuilt `BambuStudio.dll` in the repository. Reason: binaries are strictly bound to application versions, and AGPL requires providing the complete corresponding source code when distributing binaries.

15.2 If the installer ships as a prebuilt binary, its source code and build scripts are published alongside it, satisfying AGPL-3.0.

15.3 For binaries obtained elsewhere that claim to come from this project, **their origin and integrity cannot be guaranteed by this project**. The safety, legality, and compliance of binaries redistributed by third parties are the **sole** responsibility of that third party.

15.4 You must not publish **modified** installers, DLLs, or patches in this project's name unless clearly marked as "unofficial modified build" and retaining all original licenses and disclaimers. **Any consequences of impersonating this project are borne by the impersonator, and the maintainer reserves the right to pursue them.**

---

## 16. Privacy and Local Data

16.1 **The installer does not connect to the network, collect, or upload any data.** It contains no telemetry, statistics, crash reporting, account login, or cloud-sync functionality.

16.2 The installer accesses and writes the following paths **locally**, solely to complete installation and backup:

- `<Bambu Studio install directory>\BambuStudio.dll` (read, back up, replace)
- `<Bambu Studio install directory>\BambuStudio.dll.official.bak` (create backup)
- `<Bambu Studio install directory>\bambu-gcode-tuner.install.ini` (write install record)
- `%APPDATA%\BambuStudio\system\BBL\machine\*.json` (rewritten by the **application itself** at runtime, not by the installer)

16.3 The installer may read the **process list** to determine whether the application is running, and read **file version info and hashes** to verify compatibility. That information is **used only in local memory** — never written to disk or transmitted.

16.4 Backups, logs, and screenshots you make yourself may contain personal information (usernames, paths, serial numbers). **Redact them yourself before sharing**; the maintainer bears no responsibility for anything you disclose.

---

## 17. Revisions, Versions, and History

17.1 The maintainer reserves the right to **revise this document at any time** without prior notice.

17.2 A revision takes effect **when committed to the main branch of this repository**. You can view the complete diff of each revision through the repository's commit history.

17.3 **Continuing to use** this project after a revision constitutes acceptance of the revised content. If you do not accept it, stop using it per 11.3.

17.4 Version history:

| Version | Date | Main changes |
|---|---|---|
| v1.0 | 2026-12-07 | Initial version: unofficial notice, no warranty, 6 risk items, liability limitation, no-binary policy |
| v2.0 | 2026-12-07 | Major expansion: definitions added; itemized warranty disclaimers; 13-category risk list; catch-all for unlisted risks; indemnification; liability cap; limitation period; failure-of-essential-purpose; prohibited uses; privacy notes; language clause; jurisdictional boundaries; installer enforces reading to the end |

17.5 This document, together with `NOTICE` and `LICENSE`, forms the complete agreement; in case of conflict, regarding **liability limitation**, this document prevails.

---

## 18. General Provisions

18.1 **Severability**: if any provision of this document is found invalid, unlawful, or unenforceable, this does not affect the validity of the remaining provisions; that provision shall be interpreted restrictively to the **minimum extent necessary** to give effect to its original intent as far as possible.

18.2 **Entire agreement**: this document (together with `LICENSE` and `NOTICE`) constitutes the **entire agreement** between you and the maintainer regarding this project, superseding all prior oral or written statements, promises, and understandings.

18.3 **No waiver**: the maintainer's failure or delay in exercising any right under this document **does not constitute** a waiver of that right; a single or partial exercise does not preclude later exercise.

18.4 **Assignment**: you may not assign your rights and obligations under this document. The maintainer may assign them freely.

18.5 **Headings**: section headings are for readability only and do not affect interpretation.

18.6 **Language**: the Chinese version is the sole authoritative text. The English translation is provided for convenience only; in case of ambiguity or conflict, **the Chinese version prevails**.

18.7 **Third-party beneficiaries**: none. This document confers no rights on any third party.

18.8 **Independence**: the sections are independent; the failure of one does not affect the validity of the others.

18.9 **Survival**: Sections 4, 5, 9, 10, and 18 **survive** your cessation of use of this project.

---

## 19. Governing Law and Dispute Resolution

19.1 The formation, validity, interpretation, performance, and dispute resolution of this document are governed by **the laws of the People's Republic of China** (excluding the laws of Hong Kong, Macao, and Taiwan regions), excluding conflict-of-law rules.

19.2 Disputes arising from this document shall first be resolved through **friendly negotiation**; failing that, they shall be submitted to **the people's court with jurisdiction at the maintainer's principal place of residence**.

19.3 **Statutory consumer rights are unaffected**: where you enjoy rights under the PRC Law on the Protection of Consumer Rights and Interests or similar laws that **cannot be excluded by agreement**, in case of conflict with this section the law prevails.

19.4 If you are located outside the People's Republic of China, you must independently confirm your local law's mandatory provisions on **exemption clauses, liability limitations, and standard terms**; this document applies to the extent permitted by the law of your location, and the excess is adjusted by local law.

---

## 20. Key Points (Summary — Does Not Replace the Full Text)

The following 10 points summarize the document. **They are reminders only and do not narrow or replace Sections 1–19**:

1. This project is **unofficial** and has **no relationship whatsoever** with the equipment manufacturer; if something goes wrong, **do not contact the manufacturer** — and it is entitled to refuse warranty anyway.
2. This project is provided **as is**, with **no warranty of any kind**.
3. After bed leveling is disabled, the old mesh is still loaded — but it may **not match the current build plate**, with **risk of plate scratching and equipment damage**.
4. After flow calibration is disabled, old coefficients are used, which **may over- or under-extrude** and may cause clogs.
5. Replacing the DLL **requires an exactly matching version**, or the application may **crash on startup**.
6. Software updates **silently overwrite** your modification.
7. You may **lose warranty, technical support, and some cloud services**.
8. To the **maximum extent permitted by applicable law, the maintainer accepts no liability**; the project is free, and the liability cap is **zero**.
9. If your actions cause a third party to claim against the maintainer, **you must fully indemnify** (Section 10).
10. **If you do not accept, do not use it.** Deleting it is all you need to do.

---

## Chinese Original (准据文本)

The authoritative text of this document is the Chinese version: `DISCLAIMER.md` in the repository root (embedded in the installer's Chinese build). This English translation is provided for convenience only; in case of any conflict or ambiguity, **the Chinese version prevails**.

**This document is not legal advice and is not an insurance policy.**
