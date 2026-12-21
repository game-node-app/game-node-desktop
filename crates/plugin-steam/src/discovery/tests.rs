//! Scanner tests over an in-memory file system.
//!
//! The `fixtures/` files follow the layout Steam writes. Their ids, paths and sizes are made up.

use super::memory::{FixedRoots, MemoryFiles};
use super::{Installed as Record, Manifest, Platform, path};

const PORTAL2: &str = include_str!("fixtures/appmanifest_portal2.acf");
const MALFORMED: &str = include_str!("fixtures/appmanifest_malformed.acf");
const LIBRARIES_WINDOWS: &str = include_str!("fixtures/libraryfolders_windows.vdf");
const LIBRARIES_FOUR: &str = include_str!("fixtures/libraryfolders_four.vdf");
const LIBRARIES_OLD: &str = include_str!("fixtures/libraryfolders_old.vdf");
const LIBRARIES_LINUX: &str = include_str!("fixtures/libraryfolders_linux.vdf");

fn acf(appid: &str, name: &str, installdir: &str) -> String {
    format!(
        "\"AppState\"\n{{\n\t\"appid\"\t\t\"{appid}\"\n\t\"name\"\t\t\"{name}\"\n\t\"StateFlags\"\t\t\"4\"\n\t\"installdir\"\t\t\"{installdir}\"\n}}\n"
    )
}

/// Adds `steamapps/appmanifest_<id>.acf` and, unless `installed` is false, the install folder.
fn game(
    files: MemoryFiles,
    library: &str,
    id: &str,
    name: &str,
    dir: &str,
    installed: bool,
) -> MemoryFiles {
    let steamapps = path::join(library, "steamapps");
    let files = files.with_file(
        &path::join(&steamapps, &format!("appmanifest_{id}.acf")),
        &acf(id, name, dir),
    );
    if installed {
        files.with_dir(&path::join(&path::join(&steamapps, "common"), dir))
    } else {
        files
    }
}

fn steam_provider(_platform: Platform) -> Manifest {
    toml::from_str(include_str!("../../../../providers/steam.toml")).unwrap()
}

fn ids(records: &[Record]) -> Vec<&str> {
    let mut ids: Vec<&str> = records.iter().map(|r| r.id.as_str()).collect();
    ids.sort_unstable();
    ids
}

fn windows_scan(files: &MemoryFiles) -> Vec<Record> {
    let roots = FixedRoots::with_home("C:\\Users\\me").with_registry(
        "Software\\Valve\\Steam",
        "SteamPath",
        "C:/Program Files (x86)/Steam",
    );
    steam_provider(Platform::Windows)
        .scan(Platform::Windows, files, &roots)
        .unwrap()
}

fn linux_scan(files: &MemoryFiles) -> Vec<Record> {
    steam_provider(Platform::Linux)
        .scan(Platform::Linux, files, &FixedRoots::with_home("/home/me"))
        .unwrap()
}

#[test]
fn windows_with_two_library_folders() {
    let main = "C:\\Program Files (x86)\\Steam";
    let files = MemoryFiles::new()
        .with_file(
            &format!("{main}\\steamapps\\libraryfolders.vdf"),
            LIBRARIES_WINDOWS,
        )
        .with_file(&format!("{main}\\steamapps\\appmanifest_620.acf"), PORTAL2)
        .with_dir(&format!("{main}\\steamapps\\common\\Portal 2"))
        .with_dir("D:\\SteamLibrary\\steamapps");
    let files = game(
        files,
        "D:\\SteamLibrary",
        "570",
        "Dota 2",
        "dota 2 beta",
        true,
    );

    let records = windows_scan(&files);
    assert_eq!(ids(&records), ["570", "620"]);

    let portal = records.iter().find(|r| r.id == "620").unwrap();
    assert_eq!(portal.name.as_deref(), Some("Portal 2"));
    assert_eq!(
        portal.install_dir,
        "C:\\Program Files (x86)\\Steam\\steamapps\\common\\Portal 2"
    );
    assert_eq!(
        portal.fields.get("state_flags").map(String::as_str),
        Some("4")
    );
    let dota = records.iter().find(|r| r.id == "570").unwrap();
    assert_eq!(
        dota.install_dir,
        "D:\\SteamLibrary\\steamapps\\common\\dota 2 beta"
    );
}

#[test]
fn the_scan_reports_the_steam_root_and_four_library_folders() {
    let main = "C:\\Program Files (x86)\\Steam";
    let mut files = MemoryFiles::new().with_file(
        &format!("{main}\\steamapps\\libraryfolders.vdf"),
        LIBRARIES_FOUR,
    );
    for library in [
        main,
        "D:\\SteamLibrary",
        "E:\\SteamLibrary",
        "F:\\SteamLibrary",
    ] {
        files = files.with_dir(&format!("{library}\\steamapps"));
    }
    let roots = FixedRoots::with_home("C:\\Users\\me").with_registry(
        "Software\\Valve\\Steam",
        "SteamPath",
        "C:/Program Files (x86)/Steam",
    );

    let scan = steam_provider(Platform::Windows)
        .scan_with_location(Platform::Windows, &files, &roots)
        .unwrap();
    assert_eq!(scan.install_root.as_deref(), Some(main));
    assert_eq!(scan.library_folders, Some(4));
    assert!(scan.records.is_empty());
}

#[test]
fn offline_library_folders_are_not_counted() {
    // The D: library is present and the E: one is not, so Steam uses two folders.
    let main = "C:\\Program Files (x86)\\Steam";
    let files = MemoryFiles::new()
        .with_file(
            &format!("{main}\\steamapps\\libraryfolders.vdf"),
            LIBRARIES_WINDOWS,
        )
        .with_dir(&format!("{main}\\steamapps"))
        .with_dir("D:\\SteamLibrary\\steamapps");
    let roots = FixedRoots::with_home("C:\\Users\\me").with_registry(
        "Software\\Valve\\Steam",
        "SteamPath",
        "C:/Program Files (x86)/Steam",
    );

    let scan = steam_provider(Platform::Windows)
        .scan_with_location(Platform::Windows, &files, &roots)
        .unwrap();
    assert_eq!(scan.install_root.as_deref(), Some(main));
    assert_eq!(scan.library_folders, Some(2));
}

#[test]
fn an_offline_library_folder_is_skipped_and_the_rest_appear() {
    // D: exists in the list but the drive is not there (and E: never was).
    let main = "C:\\Program Files (x86)\\Steam";
    let files = MemoryFiles::new()
        .with_file(
            &format!("{main}\\steamapps\\libraryfolders.vdf"),
            LIBRARIES_WINDOWS,
        )
        .with_file(&format!("{main}\\steamapps\\appmanifest_620.acf"), PORTAL2)
        .with_dir(&format!("{main}\\steamapps\\common\\Portal 2"));
    assert_eq!(ids(&windows_scan(&files)), ["620"]);
}

#[test]
fn steam_not_installed_is_an_empty_scan() {
    assert!(windows_scan(&MemoryFiles::new()).is_empty());
    assert!(linux_scan(&MemoryFiles::new()).is_empty());

    let scan = steam_provider(Platform::Linux)
        .scan_with_location(
            Platform::Linux,
            &MemoryFiles::new(),
            &FixedRoots::with_home("/home/me"),
        )
        .unwrap();
    assert!(scan.records.is_empty());
    assert_eq!(scan.install_root, None);
    assert_eq!(scan.library_folders, None);
}

#[test]
fn native_linux_with_a_second_library() {
    let root = "/home/me/.local/share/Steam";
    let files = MemoryFiles::new()
        .with_file(
            &format!("{root}/steamapps/libraryfolders.vdf"),
            LIBRARIES_LINUX,
        )
        .with_file(&format!("{root}/steamapps/appmanifest_620.acf"), PORTAL2)
        .with_dir(&format!("{root}/steamapps/common/Portal 2"));
    let files = game(
        files,
        "/mnt/games/SteamLibrary",
        "1245620",
        "ELDEN RING",
        "ELDEN RING",
        true,
    );

    let records = linux_scan(&files);
    assert_eq!(ids(&records), ["1245620", "620"]);
    assert_eq!(
        records.iter().find(|r| r.id == "620").unwrap().install_dir,
        "/home/me/.local/share/Steam/steamapps/common/Portal 2"
    );
}

#[test]
fn a_symlinked_native_root_yields_each_game_once() {
    let target = "/home/me/.local/share/Steam";
    let files = MemoryFiles::new()
        .with_file(&format!("{target}/steamapps/appmanifest_620.acf"), PORTAL2)
        .with_dir(&format!("{target}/steamapps/common/Portal 2"))
        .with_link("/home/me/.steam/steam", target);

    let records = linux_scan(&files);
    assert_eq!(ids(&records), ["620"]);
    assert_eq!(records.len(), 1);
}

#[test]
fn native_and_flatpak_steam_both_appear() {
    let native = "/home/me/.local/share/Steam";
    let flatpak = "/home/me/.var/app/com.valvesoftware.Steam/.local/share/Steam";
    let files = MemoryFiles::new()
        .with_file(&format!("{native}/steamapps/appmanifest_620.acf"), PORTAL2)
        .with_dir(&format!("{native}/steamapps/common/Portal 2"))
        .with_link("/home/me/.steam/steam", native);
    let files = game(
        files,
        flatpak,
        "413150",
        "Stardew Valley",
        "Stardew Valley",
        true,
    );

    assert_eq!(ids(&linux_scan(&files)), ["413150", "620"]);
}

#[test]
fn the_old_libraryfolders_format_and_config_fallback_are_read() {
    // Old format, and only in config/ (not steamapps/).
    let root = "C:\\Steam";
    let files = MemoryFiles::new()
        .with_file(
            &format!("{root}\\config\\libraryfolders.vdf"),
            LIBRARIES_OLD,
        )
        .with_dir(&format!("{root}\\steamapps"));
    let files = game(files, "D:\\Games\\Steam", "400", "Portal", "Portal", true);
    let roots = FixedRoots::default().with_registry("Software\\Valve\\Steam", "SteamPath", root);

    let records = steam_provider(Platform::Windows)
        .scan(Platform::Windows, &files, &roots)
        .unwrap();
    assert_eq!(ids(&records), ["400"]);
}

#[test]
fn one_malformed_manifest_does_not_hide_the_others() {
    let root = "/home/me/.local/share/Steam";
    let files = MemoryFiles::new()
        .with_file(&format!("{root}/steamapps/appmanifest_730.acf"), MALFORMED)
        .with_dir(&format!("{root}/steamapps/common/Broken"))
        .with_file(&format!("{root}/steamapps/appmanifest_620.acf"), PORTAL2)
        .with_dir(&format!("{root}/steamapps/common/Portal 2"));
    assert_eq!(ids(&linux_scan(&files)), ["620"]);
}

#[test]
fn a_malformed_libraryfolders_file_still_scans_the_root() {
    let root = "/home/me/.local/share/Steam";
    let files = MemoryFiles::new()
        .with_file(
            &format!("{root}/steamapps/libraryfolders.vdf"),
            "\"libraryfolders\" {",
        )
        .with_file(&format!("{root}/steamapps/appmanifest_620.acf"), PORTAL2)
        .with_dir(&format!("{root}/steamapps/common/Portal 2"));
    assert_eq!(ids(&linux_scan(&files)), ["620"]);
}

#[test]
fn unusable_manifests_are_skipped() {
    let root = "/home/me/.local/share/Steam";
    let mut files = MemoryFiles::new();
    // Not installed (no common/ folder), non-numeric app id, traversal in installdir, unreadable.
    files = game(files, root, "1", "Not Installed", "Gone", false);
    files = game(files, root, "abc", "Bad Id", "Bad Id", true);
    files = game(files, root, "3", "Traversal", "../../etc", true);
    files = game(files, root, "4", "Unreadable", "Unreadable", true)
        .with_unreadable(&format!("{root}/steamapps/appmanifest_4.acf"));
    files = game(files, root, "5", "Fine", "Fine", true);
    assert_eq!(ids(&linux_scan(&files)), ["5"]);
}

#[test]
fn tools_runtimes_and_proton_are_not_games() {
    let root = "/home/me/.local/share/Steam";
    let mut files = MemoryFiles::new();
    for (id, name, dir) in [
        (
            "228980",
            "Steamworks Common Redistributables",
            "Steamworks Shared",
        ),
        (
            "1628350",
            "Steam Linux Runtime 3.0 (sniper)",
            "SteamLinuxRuntime_sniper",
        ),
        ("1493710", "Proton Experimental", "Proton - Experimental"),
        ("2805730", "Proton 9.0", "Proton 9.0"),
        ("620", "Portal 2", "Portal 2"),
    ] {
        files = game(files, root, id, name, dir, true);
    }
    assert_eq!(ids(&linux_scan(&files)), ["620"]);
}

#[test]
fn a_game_in_two_libraries_appears_once() {
    let root = "/home/me/.local/share/Steam";
    let files = MemoryFiles::new().with_file(
        &format!("{root}/steamapps/libraryfolders.vdf"),
        LIBRARIES_LINUX,
    );
    let files = game(files, root, "620", "Portal 2", "Portal 2", true);
    let files = game(
        files,
        "/mnt/games/SteamLibrary",
        "620",
        "Portal 2",
        "Portal 2",
        true,
    );
    let records = linux_scan(&files);
    assert_eq!(records.len(), 1);
    assert!(records[0].install_dir.starts_with(root));
}

#[test]
fn launch_and_install_uris_come_from_the_scanned_record() {
    let root = "/home/me/.local/share/Steam";
    let files = game(
        MemoryFiles::new(),
        root,
        "620",
        "Portal 2",
        "Portal 2",
        true,
    );
    let records = linux_scan(&files);
    let steam = steam_provider(Platform::Linux);
    assert_eq!(records[0].id, "620");
    assert_eq!(steam.launch.unwrap().uri, "steam://rungameid/{id}");
    assert_eq!(steam.install.unwrap().uri, "steam://nav/games/details/{id}");
}

/// Acceptance helper: run on a machine with Steam to prove the facts against the real library.
#[test]
#[ignore = "reads the local Steam install"]
fn resolves_the_reference_steam_library() {
    let scan = steam_provider(Platform::Linux)
        .scan_with_location(Platform::Linux, &super::StdFiles, &super::SystemRoots)
        .unwrap();
    for record in &scan.records {
        if record.fields.contains_key("execution") {
            println!("{} {:?} {:?}", record.id, record.name, record.fields);
        }
    }
    let facts = |id: &str| {
        scan.records
            .iter()
            .find(|record| record.id == id)
            .map(|record| record.fields.clone())
            .unwrap_or_default()
    };
    assert_eq!(
        facts("570").get("execution").map(String::as_str),
        Some("native")
    );
    assert_eq!(
        facts("570").get("execution_short").map(String::as_str),
        Some("sniper 3.0")
    );
    assert_eq!(
        facts("3678970").get("execution").map(String::as_str),
        Some("proton")
    );
    assert_eq!(
        facts("3678970").get("native_build").map(String::as_str),
        Some("unavailable")
    );
}

#[derive(Clone, Debug)]
enum FixtureNode {
    Dict(Vec<(&'static str, FixtureNode)>),
    Text(&'static str),
}

fn write_fixture(node: &FixtureNode, keys: &mut Vec<String>, out: &mut Vec<u8>) {
    let FixtureNode::Dict(entries) = node else {
        return;
    };
    for (key, value) in entries {
        let index = keys
            .iter()
            .position(|entry| entry == key)
            .unwrap_or_else(|| {
                keys.push((*key).to_owned());
                keys.len() - 1
            });
        match value {
            FixtureNode::Dict(_) => {
                out.push(0x00);
                out.extend_from_slice(&(index as u32).to_le_bytes());
                write_fixture(value, keys, out);
                out.push(0x08);
            }
            FixtureNode::Text(text) => {
                out.push(0x01);
                out.extend_from_slice(&(index as u32).to_le_bytes());
                out.extend_from_slice(text.as_bytes());
                out.push(0);
            }
        }
    }
}

fn fixture_appinfo(app: FixtureNode) -> Vec<u8> {
    let mut keys = Vec::new();
    let mut blob = Vec::new();
    write_fixture(&app, &mut keys, &mut blob);
    blob.push(0x08);
    let mut file = Vec::new();
    file.extend_from_slice(&0x0756_4429u32.to_le_bytes());
    file.extend_from_slice(&1u32.to_le_bytes());
    file.extend_from_slice(&0u64.to_le_bytes());
    file.extend_from_slice(&570u32.to_le_bytes());
    file.extend_from_slice(&((60 + blob.len() as u64) as u32).to_le_bytes());
    file.extend_from_slice(&[0u8; 60]);
    file.extend_from_slice(&blob);
    file.extend_from_slice(&891_390u32.to_le_bytes());
    let mut play = Vec::new();
    write_fixture(&steamplay_fixture(), &mut keys, &mut play);
    play.push(0x08);
    file.extend_from_slice(&((60 + play.len() as u64) as u32).to_le_bytes());
    file.extend_from_slice(&[0u8; 60]);
    file.extend_from_slice(&play);
    file.extend_from_slice(&0u32.to_le_bytes());
    let table_offset = file.len() as u64;
    file[8..16].copy_from_slice(&table_offset.to_le_bytes());
    file.extend_from_slice(&(keys.len() as u32).to_le_bytes());
    for key in keys {
        file.extend_from_slice(key.as_bytes());
        file.push(0);
    }
    file
}

fn fixture_appinfo_shard(apps: Vec<(u32, FixtureNode)>) -> Vec<u8> {
    let mut keys = Vec::new();
    let mut blobs = Vec::new();
    for (id, app) in apps {
        let mut blob = Vec::new();
        write_fixture(&app, &mut keys, &mut blob);
        blob.push(0x08);
        blobs.push((id, blob));
    }
    let mut strings = Vec::new();
    for key in &keys {
        strings.extend_from_slice(key.as_bytes());
        strings.push(0);
    }
    let mut data = Vec::new();
    let mut entries = Vec::new();
    for (id, blob) in &blobs {
        let offset = data.len() as u32;
        let size = (20 + blob.len()) as u32;
        data.extend_from_slice(&[0u8; 20]);
        data.extend_from_slice(blob);
        entries.push((*id, offset, size));
    }
    let mut file = Vec::new();
    file.extend_from_slice(&0x0756_442au32.to_le_bytes());
    file.extend_from_slice(&1u32.to_le_bytes());
    file.extend_from_slice(&0u32.to_le_bytes());
    file.extend_from_slice(&0x100u32.to_le_bytes());
    file.extend_from_slice(&(entries.len() as u32).to_le_bytes());
    file.extend_from_slice(&((entries.len() as u64 * 80) as u32).to_le_bytes());
    file.extend_from_slice(&(keys.len() as u32).to_le_bytes());
    file.extend_from_slice(&(strings.len() as u32).to_le_bytes());
    file.extend_from_slice(&(data.len() as u32).to_le_bytes());
    file.extend_from_slice(&[0u8; 8]);
    for (id, offset, size) in &entries {
        file.extend_from_slice(&id.to_le_bytes());
        file.extend_from_slice(&offset.to_le_bytes());
        file.extend_from_slice(&size.to_le_bytes());
        file.extend_from_slice(&0x40u32.to_le_bytes());
        file.extend_from_slice(&[0u8; 64]);
    }
    file.extend_from_slice(&strings);
    file.extend_from_slice(&data);
    file
}

fn fixture_game(native: bool) -> FixtureNode {
    fixture_game_type(native, "game")
}

fn fixture_game_type(native: bool, app_type: &'static str) -> FixtureNode {
    let oslist = if native { "windows,linux" } else { "windows" };
    let launch = if native { "linux" } else { "windows" };
    FixtureNode::Dict(vec![(
        "appinfo",
        FixtureNode::Dict(vec![
            (
                "common",
                FixtureNode::Dict(vec![
                    ("name", FixtureNode::Text("Fixture Game")),
                    ("type", FixtureNode::Text(app_type)),
                    ("oslist", FixtureNode::Text(oslist)),
                ]),
            ),
            (
                "config",
                FixtureNode::Dict(vec![(
                    "launch",
                    FixtureNode::Dict(vec![(
                        "0",
                        FixtureNode::Dict(vec![(
                            "config",
                            FixtureNode::Dict(vec![("oslist", FixtureNode::Text(launch))]),
                        )]),
                    )]),
                )]),
            ),
        ]),
    )])
}

fn steamplay_fixture() -> FixtureNode {
    FixtureNode::Dict(vec![(
        "appinfo",
        FixtureNode::Dict(vec![(
            "extended",
            FixtureNode::Dict(vec![(
                "compat_tools",
                FixtureNode::Dict(vec![(
                    "steamlinuxruntime",
                    FixtureNode::Dict(vec![
                        ("display_name", FixtureNode::Text("Steam Linux Runtime 1.0")),
                        ("from_oslist", FixtureNode::Text("linux")),
                    ]),
                )]),
            )]),
        )]),
    )])
}

fn cache_scan(
    native: bool,
    unreadable: bool,
    cache: &mut crate::discovery::compat::LastKnown,
) -> Vec<String> {
    let root = "/home/me/.steam/steam";
    let mut files = MemoryFiles::new()
        .with_file(
            &format!("{root}/steamapps/appmanifest_570.acf"),
            &acf("570", "Fixture Game", "Fixture Game"),
        )
        .with_dir(&format!("{root}/steamapps/common/Fixture Game"))
        .with_binary(
            &format!("{root}/appcache/appinfo.vdf"),
            fixture_appinfo(fixture_game(native)),
        );
    if unreadable {
        files = files.with_unreadable(&format!("{root}/appcache/appinfo.vdf"));
    }
    let roots = FixedRoots::with_home("/home/me");
    let scan = steam_provider(Platform::Linux)
        .scan_with_location_and_cache(Platform::Linux, &files, &roots, cache)
        .unwrap();
    let fields = scan
        .records
        .iter()
        .find(|record| record.id == "570")
        .map(|record| record.fields.clone())
        .unwrap_or_default();
    vec![
        fields.get("execution").cloned().unwrap_or_default(),
        fields.get("execution_tool").cloned().unwrap_or_default(),
        fields.get("native_build").cloned().unwrap_or_default(),
    ]
}

#[test]
fn an_appinfo_type_decides_whether_the_record_is_a_game() {
    let root = "/home/me/.steam/steam";
    let roots = FixedRoots::with_home("/home/me");
    for (app_type, expected) in [("tool", 0), ("config", 0), ("dlc", 0), ("game", 1)] {
        let files = MemoryFiles::new()
            .with_file(
                &format!("{root}/steamapps/appmanifest_570.acf"),
                &acf("570", "Fixture Game", "Fixture Game"),
            )
            .with_dir(&format!("{root}/steamapps/common/Fixture Game"))
            .with_binary(
                &format!("{root}/appcache/appinfo.vdf"),
                fixture_appinfo(fixture_game_type(true, app_type)),
            );
        let scan = steam_provider(Platform::Linux)
            .scan_with_location(Platform::Linux, &files, &roots)
            .unwrap();
        assert_eq!(
            scan.records.len(),
            expected,
            "an appinfo type of {app_type} must yield {expected} record(s)"
        );
    }
}

#[test]
fn a_sharded_appinfo_cache_resolves_native_execution_facts() {
    let root = "/home/me/.steam/steam";
    let files = MemoryFiles::new()
        .with_file(
            &format!("{root}/steamapps/appmanifest_570.acf"),
            &acf("570", "Fixture Game", "Fixture Game"),
        )
        .with_dir(&format!("{root}/steamapps/common/Fixture Game"))
        .with_binary(
            &format!("{root}/appcache/appinfo/appinfo_00.vdf"),
            fixture_appinfo_shard(vec![(570, fixture_game(true))]),
        )
        .with_binary(
            &format!("{root}/appcache/appinfo/appinfo_01.vdf"),
            fixture_appinfo_shard(vec![(891_390, steamplay_fixture())]),
        );
    let roots = FixedRoots::with_home("/home/me");
    let scan = steam_provider(Platform::Linux)
        .scan_with_location(Platform::Linux, &files, &roots)
        .unwrap();
    let record = scan
        .records
        .iter()
        .find(|record| record.id == "570")
        .expect("the installed game is scanned");
    assert_eq!(
        record.fields.get("execution").map(String::as_str),
        Some("native")
    );
    assert_eq!(
        record.fields.get("execution_tool").map(String::as_str),
        Some("Steam Linux Runtime 1.0")
    );
    assert_eq!(
        record.fields.get("native_build").map(String::as_str),
        Some("available")
    );
}

#[test]
fn a_degraded_scan_keeps_last_known_facts_and_a_readable_scan_replaces_them() {
    use crate::discovery::compat::LastKnown;

    let mut cache = LastKnown::default();
    assert_eq!(
        cache_scan(true, false, &mut cache),
        ["native", "Steam Linux Runtime 1.0", "available"]
    );
    assert_eq!(
        cache_scan(true, true, &mut cache),
        ["native", "Steam Linux Runtime 1.0", "available"],
        "a transient unreadable cache keeps the last facts"
    );

    let mut fresh = LastKnown::default();
    assert_eq!(
        cache_scan(true, true, &mut fresh),
        ["", "", ""],
        "the first degraded scan has nothing to keep"
    );

    assert_eq!(
        cache_scan(false, false, &mut cache),
        ["proton", "", "unavailable"],
        "a readable scan replaces the facts and drops the Windows-only tool name"
    );
}
