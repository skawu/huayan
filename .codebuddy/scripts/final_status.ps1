$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
Write-Output '--- HEAD ---'
git -C $root log -1 --format='%H %s'
Write-Output '--- REMOTE ---'
$branch = git -C $root rev-parse --abbrev-ref HEAD
git -C $root ls-remote origin ('refs/heads/' + $branch)
Write-Output '--- WORKTREE ---'
git -C $root status --short
Write-Output '--- DESIGNER PROC ---'
Write-Output ('COUNT=' + @(Get-Process -Name HuayanDesigner -ErrorAction SilentlyContinue).Count)
Write-Output '--- TRACKED TMP ---'
Write-Output ('COUNT=' + @(git -C $root ls-files 'tmp/*').Count)
