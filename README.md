# libgit2.mbt

MoonBit bindings for [libgit2](https://libgit2.org/) - Git operations from MoonBit.

## Features

- Repository operations (open, init, clone)
- Commit history traversal
- Branch and tag management
- Status and diff operations
- Tree and blob access
- Index operations
- Remote operations
- And more...

## Installation

### Prerequisites

Install libgit2 on your system:

**macOS (Homebrew):**
```bash
brew install libgit2
```

**Ubuntu/Debian:**
```bash
sudo apt-get install libgit2-dev
```

**Fedora:**
```bash
sudo dnf install libgit2-devel
```

### Add to your project

Add to your `moon.mod.json`:
```json
{
  "deps": {
    "username/libgit2": "0.1.0"
  }
}
```

## Usage

### Basic Example

```moonbit
fn main {
  // Initialize libgit2
  if not(@libgit2.git_init()) {
    println("Failed to load libgit2")
    return
  }

  // Open repository
  match @libgit2.Repository::open(".") {
    Some(repo) => {
      println("Repository: \{repo.path()}")

      // Get recent commits
      let commits = repo.log(5)
      for commit in commits {
        println("[\{commit.id.substring(0, 7)}] \{commit.summary}")
      }

      repo.close()
    }
    None => println("Failed to open repository")
  }

  @libgit2.git_shutdown()
}
```

### More Examples

See the [examples/](./examples/) directory for more usage examples:

- [basic](./examples/basic/) - Simple repository operations
- [advanced](./examples/advanced/) - Advanced features (branches, remotes, etc.)

## API Documentation

Run `moon doc` to generate API documentation.

### Core Types

- `Repository` - Git repository handle
- `CommitInfo` - Commit information
- `BranchInfo` - Branch information
- `RemoteInfo` - Remote repository information
- `DiffStats` - Diff statistics
- `Tree`, `Blob`, `Index` - Git object types

### Main Functions

#### Repository Operations
```moonbit
Repository::open(path: String) -> Repository?
Repository::init(path: String, is_bare: Bool) -> Repository?
Repository::close(self: Repository) -> Unit
```

#### Commit Operations
```moonbit
Repository::log(self: Repository, max_count: Int) -> Array[CommitInfo]
Repository::head_commit(self: Repository) -> CommitInfo?
```

#### Branch Operations
```moonbit
Repository::branches(self: Repository, include_remote: Bool) -> Array[BranchInfo]
Repository::current_branch(self: Repository) -> String?
```

See [lib/run.mbt](./lib/run.mbt) for the complete API.

## Testing

Run tests:
```bash
moon test --target native
```

## Architecture

This library uses a 3-layer architecture:

```
MoonBit API (lib/run.mbt)
    ↓
C Wrapper (lib/stub.c)
    ↓
libgit2 (dynamic library)
```

The C wrapper handles:
- Dynamic library loading (dlopen/dlsym)
- Type conversion (MoonBit Bytes ↔ C strings)
- Memory management
- Platform-specific paths (macOS, Linux)

## Platform Support

- **macOS**: ✓ (Intel & Apple Silicon)
- **Linux**: ✓
- **Windows**: Not yet tested

## License

MIT License - See [LICENSE](./LICENSE) for details.

## Contributing

Contributions welcome! Please open an issue or pull request.

## Related

- [libgit2 Documentation](https://libgit2.org/docs/)
- [MoonBit Documentation](https://docs.moonbitlang.com/)
