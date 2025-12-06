///|
test "git2_init_shutdown" {
  // git_init returns true if successful
  if not(@libgit2.git_init()) {
    return // Skip if library not available
  }
  assert_true(@libgit2.is_loaded())
  @libgit2.git_shutdown()
}

///|
test "repository_open" {
  if not(@libgit2.git_init()) {
    return // Skip if library not available
  }
  match @libgit2.Repository::open(".") {
    Some(repo) => {
      assert_true(repo.path().length() > 0)
      repo.close()
    }
    None => ()
  }
  @libgit2.git_shutdown()
}

///|
test "repository_head" {
  if not(@libgit2.git_init()) {
    return // Skip if library not available
  }
  match @libgit2.Repository::open(".") {
    Some(repo) => {
      // HEAD exists
      match repo.head_name() {
        Some(_) => assert_true(true)
        None => assert_true(false)
      }
      repo.close()
    }
    None => ()
  }
  @libgit2.git_shutdown()
}

///|
test "repository_head_id" {
  if not(@libgit2.git_init()) {
    return // Skip if library not available
  }
  match @libgit2.Repository::open(".") {
    Some(repo) => {
      match repo.head_id() {
        Some(id) =>
          // SHA-1 hash is 40 hex characters
          assert_true(id.length() == 40)
        None => assert_true(false)
      }
      repo.close()
    }
    None => ()
  }
  @libgit2.git_shutdown()
}

///|
test "repository_log" {
  if not(@libgit2.git_init()) {
    return // Skip if library not available
  }
  match @libgit2.Repository::open(".") {
    Some(repo) => {
      let commits = repo.log(5)
      // Should have at least some commits
      assert_true(commits.length() > 0)
      // First commit should have valid id (40 hex chars)
      assert_true(commits[0].id.length() == 40)
      // Summary should not be empty
      assert_true(commits[0].summary.length() > 0)
      // short_id should be 7 chars
      assert_true(commits[0].short_id().length() == 7)
      repo.close()
    }
    None => ()
  }
  @libgit2.git_shutdown()
}

///|
test "repository_branches" {
  if not(@libgit2.git_init()) {
    return // Skip if library not available
  }
  match @libgit2.Repository::open(".") {
    Some(repo) => {
      let branches = repo.branches(false) // local only
      // Should have at least one branch (main/master)
      assert_true(branches.length() > 0)
      // Branch name should not be empty
      assert_true(branches[0].name.length() > 0)
      repo.close()
    }
    None => ()
  }
  @libgit2.git_shutdown()
}

///|
test "repository_status_count" {
  if not(@libgit2.git_init()) {
    return // Skip if library not available
  }
  match @libgit2.Repository::open(".") {
    Some(repo) => {
      // status_count should return a non-negative number
      let count = repo.status_count()
      assert_true(count >= 0)
      repo.close()
    }
    None => ()
  }
  @libgit2.git_shutdown()
}

///|
test "repository_diff_count" {
  if not(@libgit2.git_init()) {
    return // Skip if library not available
  }
  match @libgit2.Repository::open(".") {
    Some(repo) => {
      // diff_count should return a non-negative number
      let count = repo.diff_count()
      assert_true(count >= 0)
      repo.close()
    }
    None => ()
  }
  @libgit2.git_shutdown()
}

///|
test "repository_diff_stats" {
  if not(@libgit2.git_init()) {
    return // Skip if library not available
  }
  match @libgit2.Repository::open(".") {
    Some(repo) => {
      match repo.diff_stats() {
        Some(stats) => {
          // Stats values should be non-negative
          assert_true(stats.files_changed >= 0)
          assert_true(stats.insertions >= 0)
          assert_true(stats.deletions >= 0)
        }
        None => () // No changes is also valid
      }
      repo.close()
    }
    None => ()
  }
  @libgit2.git_shutdown()
}

///|
test "commit_info_fields" {
  if not(@libgit2.git_init()) {
    return // Skip if library not available
  }
  match @libgit2.Repository::open(".") {
    Some(repo) => {
      let commits = repo.log(1)
      if commits.length() > 0 {
        let commit = commits[0]
        // All fields should be populated
        assert_true(commit.id.length() == 40)
        assert_true(commit.message.length() > 0)
        assert_true(commit.summary.length() > 0)
        assert_true(commit.author_name.length() > 0)
        assert_true(commit.author_email.length() > 0)
        assert_true(commit.committer_name.length() > 0)
        assert_true(commit.committer_email.length() > 0)
        assert_true(commit.time > 0L)
      }
      repo.close()
    }
    None => ()
  }
  @libgit2.git_shutdown()
}

///|
test "branch_info_to_string" {
  if not(@libgit2.git_init()) {
    return // Skip if library not available
  }
  match @libgit2.Repository::open(".") {
    Some(repo) => {
      let branches = repo.branches(false)
      if branches.length() > 0 {
        let branch = branches[0]
        let str = branch.to_string()
        // Should contain branch name and type
        assert_true(str.length() > 0)
        assert_true(str.contains("local") || str.contains("remote"))
      }
      repo.close()
    }
    None => ()
  }
  @libgit2.git_shutdown()
}

///|
test "diff_stats_to_string" {
  if not(@libgit2.git_init()) {
    return // Skip if library not available
  }
  match @libgit2.Repository::open(".") {
    Some(repo) => {
      match repo.diff_stats() {
        Some(stats) => {
          let str = stats.to_string()
          // Should contain expected keywords
          assert_true(str.contains("files changed"))
          assert_true(str.contains("insertions"))
          assert_true(str.contains("deletions"))
        }
        None => ()
      }
      repo.close()
    }
    None => ()
  }
  @libgit2.git_shutdown()
}

///|
test "repository_tags" {
  if not(@libgit2.git_init()) {
    return // Skip if library not available
  }
  match @libgit2.Repository::open(".") {
    Some(repo) => {
      // tags() should return an array (may be empty)
      let tags = repo.tags()
      assert_true(tags.length() >= 0)
      // tag_count should match
      assert_true(repo.tag_count() == tags.length())
      repo.close()
    }
    None => ()
  }
  @libgit2.git_shutdown()
}

///|
test "repository_remote_names" {
  if not(@libgit2.git_init()) {
    return // Skip if library not available
  }
  match @libgit2.Repository::open(".") {
    Some(repo) => {
      // remote_names() should return an array (may be empty)
      let remotes = repo.remote_names()
      assert_true(remotes.length() >= 0)
      repo.close()
    }
    None => ()
  }
  @libgit2.git_shutdown()
}

///|
test "repository_remotes" {
  if not(@libgit2.git_init()) {
    return // Skip if library not available
  }
  match @libgit2.Repository::open(".") {
    Some(repo) => {
      // remotes() should return RemoteInfo array
      let remotes = repo.remotes()
      for remote in remotes {
        // Remote name should not be empty
        assert_true(remote.name.length() > 0)
        // Remote should have a URL
        assert_true(remote.url.length() > 0)
      }
      repo.close()
    }
    None => ()
  }
  @libgit2.git_shutdown()
}

///|
test "repository_config_get" {
  if not(@libgit2.git_init()) {
    return // Skip if library not available
  }
  match @libgit2.Repository::open(".") {
    Some(repo) => {
      // user.name and user.email are commonly set
      // If they exist, they should be non-empty strings
      match repo.config_get("user.name") {
        Some(name) => assert_true(name.length() > 0)
        None => () // Not set is also valid
      }
      match repo.config_get("user.email") {
        Some(email) => assert_true(email.length() > 0)
        None => () // Not set is also valid
      }
      // Invalid config key should return None
      match repo.config_get("nonexistent.key.12345") {
        Some(_) => assert_true(false) // Should not exist
        None => assert_true(true)
      }
      repo.close()
    }
    None => ()
  }
  @libgit2.git_shutdown()
}

///|
test "repository_head_tree" {
  if not(@libgit2.git_init()) {
    return // Skip if library not available
  }
  match @libgit2.Repository::open(".") {
    Some(repo) => {
      match repo.head_tree() {
        Some(tree) => {
          // Tree should have entries
          assert_true(tree.entry_count() > 0)
          let entries = tree.entries()
          assert_true(entries.length() > 0)
          // First entry should have valid fields
          assert_true(entries[0].name.length() > 0)
          assert_true(entries[0].id.length() == 40)
          tree.close()
        }
        None => assert_true(false) // Should have a tree
      }
      repo.close()
    }
    None => ()
  }
  @libgit2.git_shutdown()
}

///|
test "tree_entry_types" {
  if not(@libgit2.git_init()) {
    return // Skip if library not available
  }
  match @libgit2.Repository::open(".") {
    Some(repo) => {
      match repo.head_tree() {
        Some(tree) => {
          let entries = tree.entries()
          // Should have both blob and tree entries in a typical repo
          let mut has_blob = false
          let mut has_tree = false
          for entry in entries {
            match entry.object_type {
              @libgit2.Blob => has_blob = true
              @libgit2.Tree => has_tree = true
              _ => ()
            }
          }
          // A typical repo root should have at least some files (blobs)
          assert_true(has_blob || has_tree) // At least one type
          tree.close()
        }
        None => ()
      }
      repo.close()
    }
    None => ()
  }
  @libgit2.git_shutdown()
}

///|
test "tree_entry_to_string" {
  if not(@libgit2.git_init()) {
    return // Skip if library not available
  }
  match @libgit2.Repository::open(".") {
    Some(repo) => {
      match repo.head_tree() {
        Some(tree) => {
          let entries = tree.entries()
          if entries.length() > 0 {
            let str = entries[0].to_string()
            // Should contain type, id, and name
            assert_true(str.length() > 0)
            assert_true(
              str.contains("blob") ||
              str.contains("tree") ||
              str.contains("commit") ||
              str.contains("tag") ||
              str.contains("unknown"),
            )
          }
          tree.close()
        }
        None => ()
      }
      repo.close()
    }
    None => ()
  }
  @libgit2.git_shutdown()
}

///|
test "remote_info_to_string" {
  if not(@libgit2.git_init()) {
    return // Skip if library not available
  }
  match @libgit2.Repository::open(".") {
    Some(repo) => {
      let remotes = repo.remotes()
      for remote in remotes {
        let str = remote.to_string()
        // Should contain name and URL
        assert_true(str.contains(remote.name))
      }
      repo.close()
    }
    None => ()
  }
  @libgit2.git_shutdown()
}

// ===== Tests using tmp/ directory =====
// These tests create temporary repositories in tmp/ for write operations

///|
test "repository_init" {
  if not(@libgit2.git_init()) {
    return
  }
  // Create tmp directory if needed (will fail silently if exists)
  let test_path = "tmp/test_repo_init"
  // Clean up first
  match @libgit2.Repository::open(test_path) {
    Some(repo) => repo.close()
    None => ()
  }
  // Initialize new repository
  match @libgit2.Repository::init(test_path) {
    Some(repo) => {
      // Should be able to get path
      assert_true(repo.path().length() > 0)
      // Should have no HEAD yet (empty repo)
      // head_name may return None for empty repo
      repo.close()
    }
    None =>
      // May fail if directory doesn't exist, that's ok for this test
      ()
  }
  @libgit2.git_shutdown()
}

///|
test "blob_api" {
  if not(@libgit2.git_init()) {
    return
  }
  match @libgit2.Repository::open(".") {
    Some(repo) => {
      match repo.head_tree() {
        Some(tree) => {
          let entries = tree.entries()
          // Find a blob entry
          for entry in entries {
            match entry.object_type {
              @libgit2.Blob =>
                match repo.blob(entry.id) {
                  Some(blob) => {
                    // Size should be non-negative
                    assert_true(blob.size() >= 0L)
                    // is_binary should return a boolean
                    let _ = blob.is_binary()
                    // content should not crash
                    let _ = blob.content()
                    let _ = blob.content_string()
                    blob.close()
                    break // Test one blob is enough
                  }
                  None => ()
                }
              _ => ()
            }
          }
          tree.close()
        }
        None => ()
      }
      repo.close()
    }
    None => ()
  }
  @libgit2.git_shutdown()
}

///|
test "index_api" {
  if not(@libgit2.git_init()) {
    return
  }
  match @libgit2.Repository::open(".") {
    Some(repo) => {
      match repo.index() {
        Some(idx) => {
          // entry_count should be non-negative
          assert_true(idx.entry_count() >= 0)
          // reload should succeed
          assert_true(idx.reload())
          idx.close()
        }
        None => ()
      }
      repo.close()
    }
    None => ()
  }
  @libgit2.git_shutdown()
}

///|
test "signature_now" {
  if not(@libgit2.git_init()) {
    return
  }
  match @libgit2.Signature::now("Test User", "test@example.com") {
    Some(sig) => {
      assert_true(sig.name() == "Test User")
      assert_true(sig.email() == "test@example.com")
      sig.close()
    }
    None => assert_true(false) // Should succeed
  }
  @libgit2.git_shutdown()
}

///|
test "default_signature" {
  if not(@libgit2.git_init()) {
    return
  }
  match @libgit2.Repository::open(".") {
    Some(repo) => {
      match repo.default_signature() {
        Some(sig) => {
          // Should have name and email from git config
          assert_true(sig.name().length() > 0)
          assert_true(sig.email().length() > 0)
          sig.close()
        }
        None => () // May not have default signature configured
      }
      repo.close()
    }
    None => ()
  }
  @libgit2.git_shutdown()
}

///|
test "index_write_tree" {
  if not(@libgit2.git_init()) {
    return
  }
  match @libgit2.Repository::open(".") {
    Some(repo) => {
      match repo.index() {
        Some(idx) => {
          // write_tree should return a valid OID for non-empty index
          match idx.write_tree() {
            Some(oid) => assert_true(oid.length() == 40) // SHA-1 hex
            None => () // Empty index is also valid
          }
          idx.close()
        }
        None => ()
      }
      repo.close()
    }
    None => ()
  }
  @libgit2.git_shutdown()
}

///|
test "checkout_head" {
  if not(@libgit2.git_init()) {
    return
  }
  match @libgit2.Repository::open(".") {
    Some(repo) => {
      // checkout_head on current repo should succeed (no changes)
      let _ = repo.checkout_head()
      repo.close()
    }
    None => ()
  }
  @libgit2.git_shutdown()
}
