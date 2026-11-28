"""Include the real scoped cleanup implementation in the host regression test."""
from pathlib import Path
repo = Path(__file__).resolve().parents[1]
source = (repo / 'installer/system.c').read_text()
start = source.index('int RemoveBackupTargetFolder(')
end = source.index('\nstatic int DeleteFolderIfEmpty', start)
(repo / 'tests/cleanup_actual.inc').write_text(source[start:end] + '\n')
