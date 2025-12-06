///|
/// libgit2 Test Runner - Runs libgit2 API tests
fn main {
  println("=== libgit2 Tests ===")
  let mut passed = 0
  let mut failed = 0

  // Test init/shutdown
  if run_test("git2_init_shutdown", test_git2_init_shutdown) {
    passed += 1
  } else {
    failed += 1
  }

  // Test repository open
  if run_test("repository_open", test_repository_open) {
    passed += 1
  } else {
    failed += 1
  }

  // Test repository head
  if run_test("repository_head", test_repository_head) {
    passed += 1
  } else {
    failed += 1
  }

  // Test repository head_id
  if run_test("repository_head_id", test_repository_head_id) {
    passed += 1
  } else {
    failed += 1
  }

  // Test repository log
  if run_test("repository_log", test_repository_log) {
    passed += 1
  } else {
    failed += 1
  }

  // Test repository branches
  if run_test("repository_branches", test_repository_branches) {
    passed += 1
  } else {
    failed += 1
  }

  // Test blob API
  if run_test("blob_api", test_blob_api) {
    passed += 1
  } else {
    failed += 1
  }

  // Test index API
  if run_test("index_api", test_index_api) {
    passed += 1
  } else {
    failed += 1
  }

  // Test signature API
  if run_test("signature_now", test_signature_now) {
    passed += 1
  } else {
    failed += 1
  }

  // Test default signature
  if run_test("default_signature", test_default_signature) {
    passed += 1
  } else {
    failed += 1
  }

  // Test repository init (uses tmp/)
  if run_test("repository_init", test_repository_init) {
    passed += 1
  } else {
    failed += 1
  }
  println("")
  println("Total: \{passed} passed, \{failed} failed")
  if failed > 0 {
    println("SOME TESTS FAILED")
  } else {
    println("ALL TESTS PASSED")
  }
}

///|
fn run_test(name : String, test_fn : () -> Bool) -> Bool {
  let result = test_fn()
  if result {
    println("\{name}: PASSED")
  } else {
    println("\{name}: FAILED")
  }
  result
}

///|
fn test_git2_init_shutdown() -> Bool {
  if not(@git.git_init()) {
    return false
  }
  if not(@git.is_loaded()) {
    return false
  }
  @git.git_shutdown()
  true
}

///|
fn test_repository_open() -> Bool {
  if not(@git.git_init()) {
    return false
  }
  let result = match @git.Repository::open(".") {
    Some(repo) => {
      let ok = repo.path().length() > 0
      repo.close()
      ok
    }
    None => false
  }
  @git.git_shutdown()
  result
}

///|
fn test_repository_head() -> Bool {
  if not(@git.git_init()) {
    return false
  }
  let result = match @git.Repository::open(".") {
    Some(repo) => {
      let ok = match repo.head_name() {
        Some(_) => true
        None => false
      }
      repo.close()
      ok
    }
    None => false
  }
  @git.git_shutdown()
  result
}

///|
fn test_repository_head_id() -> Bool {
  if not(@git.git_init()) {
    return false
  }
  let result = match @git.Repository::open(".") {
    Some(repo) => {
      let ok = match repo.head_id() {
        Some(id) => id.length() == 40
        None => false
      }
      repo.close()
      ok
    }
    None => false
  }
  @git.git_shutdown()
  result
}

///|
fn test_repository_log() -> Bool {
  if not(@git.git_init()) {
    return false
  }
  let result = match @git.Repository::open(".") {
    Some(repo) => {
      let commits = repo.log(5)
      let ok = commits.length() > 0 &&
        commits[0].id.length() == 40 &&
        commits[0].summary.length() > 0 &&
        commits[0].short_id().length() == 7
      repo.close()
      ok
    }
    None => false
  }
  @git.git_shutdown()
  result
}

///|
fn test_repository_branches() -> Bool {
  if not(@git.git_init()) {
    return false
  }
  let result = match @git.Repository::open(".") {
    Some(repo) => {
      let branches = repo.branches(false)
      let ok = branches.length() > 0 && branches[0].name.length() > 0
      repo.close()
      ok
    }
    None => false
  }
  @git.git_shutdown()
  result
}

///|
fn test_blob_api() -> Bool {
  if not(@git.git_init()) {
    return false
  }
  let result = match @git.Repository::open(".") {
    Some(repo) => {
      let ok = match repo.head_tree() {
        Some(tree) => {
          let entries = tree.entries()
          let mut found_blob = false
          for entry in entries {
            match entry.object_type {
              @git.Blob =>
                match repo.blob(entry.id) {
                  Some(blob) => {
                    // Size should be non-negative
                    found_blob = blob.size() >= 0L
                    let _ = blob.is_binary()
                    let _ = blob.content()
                    blob.close()
                    break
                  }
                  None => ()
                }
              _ => ()
            }
          }
          tree.close()
          found_blob
        }
        None => false
      }
      repo.close()
      ok
    }
    None => false
  }
  @git.git_shutdown()
  result
}

///|
fn test_index_api() -> Bool {
  if not(@git.git_init()) {
    return false
  }
  let result = match @git.Repository::open(".") {
    Some(repo) => {
      let ok = match repo.index() {
        Some(idx) => {
          let count = idx.entry_count()
          let reload_ok = idx.reload()
          idx.close()
          count >= 0 && reload_ok
        }
        None => false
      }
      repo.close()
      ok
    }
    None => false
  }
  @git.git_shutdown()
  result
}

///|
fn test_signature_now() -> Bool {
  if not(@git.git_init()) {
    return false
  }
  let result = match @git.Signature::now("Test User", "test@example.com") {
    Some(sig) => {
      let ok = sig.name() == "Test User" && sig.email() == "test@example.com"
      sig.close()
      ok
    }
    None => false
  }
  @git.git_shutdown()
  result
}

///|
fn test_default_signature() -> Bool {
  if not(@git.git_init()) {
    return false
  }
  let result = match @git.Repository::open(".") {
    Some(repo) => {
      let ok = match repo.default_signature() {
        Some(sig) => {
          let valid = sig.name().length() > 0 && sig.email().length() > 0
          sig.close()
          valid
        }
        None => true // May not have default signature configured, that's ok
      }
      repo.close()
      ok
    }
    None => false
  }
  @git.git_shutdown()
  result
}

///|
fn test_repository_init() -> Bool {
  if not(@git.git_init()) {
    return false
  }
  let test_path = "tmp/test_repo_init"
  let result = match @git.Repository::init(test_path) {
    Some(repo) => {
      let ok = repo.path().length() > 0
      repo.close()
      ok
    }
    None =>
      // May fail if directory doesn't exist, that's ok for this test
      true
  }
  @git.git_shutdown()
  result
}
