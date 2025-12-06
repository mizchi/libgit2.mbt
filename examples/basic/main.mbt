///|
/// libgit2 Demo - Shows basic git operations using libgit2 bindings
fn main {
  println("=== libgit2 Demo (dlopen) ===")

  // ライブラリを初期化（dlopen でロード）
  if not(@git.git_init()) {
    println("Failed to load libgit2 library")
    println("Make sure libgit2 is installed:")
    println("  macOS: brew install libgit2")
    println("  Linux: apt install libgit2-dev")
    return
  }
  println("libgit2 loaded successfully")

  // 現在のディレクトリのリポジトリを開く
  match @git.Repository::open(".") {
    Some(repo) => {
      println("Repository opened: \{repo.path()}")

      // HEAD情報
      match repo.head_name() {
        Some(name) => println("HEAD: \{name}")
        None => println("HEAD: (detached)")
      }
      match repo.head_id() {
        Some(id) => {
          let short_id = take_first_n(id, 7)
          println("HEAD commit: \{short_id}")
        }
        None => ()
      }

      // ブランチ一覧
      println("\nBranches:")
      let branches = repo.branches(true)
      for branch in branches {
        println("  \{branch.to_string()}")
      }

      // ワーキングツリーの状態
      let status_count = repo.status_count()
      println("\nWorking tree: \{status_count} files changed")

      // 差分統計
      match repo.diff_stats() {
        Some(stats) => println("Diff: \{stats.to_string()}")
        None => println("Diff: no changes")
      }

      // コミット履歴
      println("\nRecent commits:")
      let commits = repo.log(5)
      for commit in commits {
        println("  \{commit.to_string()}")
      }

      // タグ一覧
      println("\nTags:")
      let tags = repo.tags()
      if tags.length() == 0 {
        println("  (no tags)")
      } else {
        for tag in tags {
          println("  \{tag}")
        }
      }

      // リモート一覧
      println("\nRemotes:")
      let remotes = repo.remotes()
      if remotes.length() == 0 {
        println("  (no remotes)")
      } else {
        for remote in remotes {
          println("  \{remote.to_string()}")
        }
      }

      // Git Config
      println("\nConfig:")
      match repo.config_get("user.name") {
        Some(name) => println("  user.name: \{name}")
        None => println("  user.name: (not set)")
      }
      match repo.config_get("user.email") {
        Some(email) => println("  user.email: \{email}")
        None => println("  user.email: (not set)")
      }

      // HEAD Tree
      println("\nHEAD Tree (first 10 entries):")
      match repo.head_tree() {
        Some(tree) => {
          let entries = tree.entries()
          let limit = if entries.length() < 10 { entries.length() } else { 10 }
          for i = 0; i < limit; i = i + 1 {
            println("  \{entries[i].to_string()}")
          }
          tree.close()
        }
        None => println("  (no tree)")
      }

      // Blob API (ファイル内容読み取り)
      println("\nBlob API - Read .gitignore:")
      match repo.head_tree() {
        Some(tree) => {
          let entries = tree.entries()
          for entry in entries {
            if entry.name == ".gitignore" {
              match entry.object_type {
                @git.Blob =>
                  match repo.blob(entry.id) {
                    Some(blob) => {
                      println("  Size: \{blob.size()} bytes")
                      println("  Binary: \{blob.is_binary()}")
                      let content = blob.content_string()
                      let lines = content.split("\n").collect()
                      println("  First 3 lines:")
                      let line_limit = if lines.length() < 3 {
                        lines.length()
                      } else {
                        3
                      }
                      for i = 0; i < line_limit; i = i + 1 {
                        println("    \{lines[i].to_string()}")
                      }
                      blob.close()
                    }
                    None => println("  Failed to read blob")
                  }
                _ => ()
              }
            }
          }
          tree.close()
        }
        None => println("  (no tree)")
      }

      // Index API
      println("\nIndex API:")
      match repo.index() {
        Some(idx) => {
          println("  Staged entries: \{idx.entry_count()}")
          idx.close()
        }
        None => println("  Failed to open index")
      }

      // Signature API
      println("\nSignature API:")
      match repo.default_signature() {
        Some(sig) => {
          println("  Default: \{sig.name()} <\{sig.email()}>")
          sig.close()
        }
        None => println("  No default signature")
      }
      repo.close()
    }
    None => println("Failed to open repository: \{@git.last_error()}")
  }
  @git.git_shutdown()
  println("\nDone.")
}

///|
fn take_first_n(s : String, n : Int) -> String {
  let buf = StringBuilder::new()
  let len = if s.length() < n { s.length() } else { n }
  for i = 0; i < len; i = i + 1 {
    buf.write_char(s.code_unit_at(i).to_int().unsafe_to_char())
  }
  buf.to_string()
}
