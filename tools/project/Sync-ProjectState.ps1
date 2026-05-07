param(
    [string]$Repository = "skawu/huayan",
    [string]$OutputPath = ".project-state/project-state-summary.md",
    [int]$MaxIssues = 100,
    [int]$MaxPullRequests = 50,
    [int]$StaleBranchDays = 30
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

function Assert-GitHubCli {
    if (-not (Get-Command gh -ErrorAction SilentlyContinue)) {
        throw "GitHub CLI (gh) is required."
    }
}

function Invoke-GhJson {
    param(
        [string[]]$Arguments
    )

    $result = & gh @Arguments

    if (-not $result) {
        return $null
    }

    return $result | ConvertFrom-Json
}

function Get-LatestMainSha {
    Invoke-GhJson @(
        "api",
        "repos/$Repository/commits/main"
    )
}

function Get-OpenPullRequests {
    Invoke-GhJson @(
        "pr",
        "list",
        "--repo", $Repository,
        "--state", "open",
        "--limit", "$MaxPullRequests",
        "--json", "number,title,headRefName,baseRefName,author,mergeable,updatedAt,statusCheckRollup"
    )
}

function Get-OpenIssues {
    Invoke-GhJson @(
        "issue",
        "list",
        "--repo", $Repository,
        "--state", "open",
        "--limit", "$MaxIssues",
        "--json", "number,title,labels,updatedAt"
    )
}

function Get-WorkflowRuns {
    Invoke-GhJson @(
        "run",
        "list",
        "--repo", $Repository,
        "--limit", "10",
        "--json", "databaseId,workflowName,status,conclusion,headBranch,updatedAt"
    )
}

function Get-RemoteBranches {
    $branches = Invoke-GhJson @(
        "api",
        "repos/$Repository/branches?per_page=100"
    )

    if (-not $branches) {
        return @()
    }

    return @($branches)
}

function Get-BranchCommit {
    param([string]$CommitSha)

    Invoke-GhJson @(
        "api",
        "repos/$Repository/commits/$CommitSha"
    )
}

function Get-BranchCompareToMain {
    param([string]$BranchName)

    $escapedBranch = $BranchName -replace "#", "%23"

    Invoke-GhJson @(
        "api",
        "repos/$Repository/compare/main...$escapedBranch"
    )
}

function Get-EpicSuggestion {
    param([string]$Title)

    $title = $Title.ToLowerInvariant()

    if ($title -match "binding|dataflow") {
        return "DataFlow"
    }

    if ($title -match "event|action") {
        return "EventFlow"
    }

    if ($title -match "ui|design|inspector") {
        return "Industrial UI"
    }

    if ($title -match "ci|workflow|pipeline|automation") {
        return "CI Governance"
    }

    return "Needs triage"
}

function Get-StaleItems {
    param(
        [array]$Items,
        [int]$Days = 14
    )

    $threshold = (Get-Date).AddDays(-$Days)

    return $Items | Where-Object {
        [DateTime]$_.updatedAt -lt $threshold
    }
}

function Get-BranchLifecycleDecision {
    param(
        [string]$BranchName,
        [bool]$HasOpenPr,
        [bool]$IsMergedToMain,
        [bool]$IsStale,
        [int]$AheadBy
    )

    if ($BranchName -eq "main") {
        return "保留：main 永久保留"
    }

    if ($HasOpenPr) {
        return "保留：open PR 分支"
    }

    if ($BranchName -match "^release/") {
        return "需人工确认：release 分支应优先由 tag 替代"
    }

    if ($IsMergedToMain -and $AheadBy -eq 0) {
        return "建议删除：已合并且无 open PR"
    }

    if ($IsStale -and $AheadBy -eq 0) {
        return "建议删除：长期未更新且无未合并提交"
    }

    if ($IsStale) {
        return "需人工确认：长期未更新但可能存在未合并提交"
    }

    if ($BranchName -match "^(feature|fix|docs|test|chore)/") {
        return "需人工确认：无 open PR 的工作分支"
    }

    return "保留：未命中清理规则"
}

Assert-GitHubCli

$mainCommit = Get-LatestMainSha
$pullRequests = Get-OpenPullRequests
$issues = Get-OpenIssues
$workflowRuns = Get-WorkflowRuns
$remoteBranches = Get-RemoteBranches

$openPrBranchMap = @{}
foreach ($pr in $pullRequests) {
    if ($pr.headRefName) {
        $openPrBranchMap[$pr.headRefName] = $pr
    }
}

$branchSummaries = @()
$branchStaleThreshold = (Get-Date).AddDays(-$StaleBranchDays)

foreach ($branch in $remoteBranches) {
    $name = $branch.name
    $sha = $branch.commit.sha
    $hasOpenPr = $openPrBranchMap.ContainsKey($name)
    $commitDate = $null
    $aheadBy = 0
    $behindBy = 0
    $compareStatus = "unknown"

    try {
        $branchCommit = Get-BranchCommit -CommitSha $sha
        $commitDate = [DateTime]$branchCommit.commit.committer.date
    }
    catch {
        $commitDate = $null
    }

    if ($name -ne "main") {
        try {
            $compare = Get-BranchCompareToMain -BranchName $name
            $aheadBy = [int]$compare.ahead_by
            $behindBy = [int]$compare.behind_by
            $compareStatus = $compare.status
        }
        catch {
            $compareStatus = "unknown"
        }
    }

    $isStale = $false
    if ($commitDate) {
        $isStale = $commitDate -lt $branchStaleThreshold
    }

    $isMergedToMain = ($name -ne "main" -and $aheadBy -eq 0 -and ($compareStatus -eq "behind" -or $compareStatus -eq "identical"))
    $isOrphan = ($name -ne "main" -and -not $hasOpenPr)
    $decision = Get-BranchLifecycleDecision -BranchName $name -HasOpenPr $hasOpenPr -IsMergedToMain $isMergedToMain -IsStale $isStale -AheadBy $aheadBy

    $branchSummaries += [pscustomobject]@{
        Name = $name
        Sha = $sha
        UpdatedAt = $commitDate
        HasOpenPr = $hasOpenPr
        AheadBy = $aheadBy
        BehindBy = $behindBy
        CompareStatus = $compareStatus
        IsMergedToMain = $isMergedToMain
        IsStale = $isStale
        IsOrphan = $isOrphan
        Decision = $decision
    }
}

$issueGroups = @{}

foreach ($issue in $issues) {
    $group = "Uncategorized"

    foreach ($label in $issue.labels) {
        if ($label.name -match "area:") {
            $group = $label.name
            break
        }
    }

    if (-not $issueGroups.ContainsKey($group)) {
        $issueGroups[$group] = @()
    }

    $issueGroups[$group] += $issue
}

$stalePrs = Get-StaleItems -Items $pullRequests
$staleIssues = Get-StaleItems -Items $issues
$mergedBranches = $branchSummaries | Where-Object { $_.IsMergedToMain -and $_.Name -ne "main" }
$staleBranches = $branchSummaries | Where-Object { $_.IsStale -and $_.Name -ne "main" }
$orphanBranches = $branchSummaries | Where-Object { $_.IsOrphan }

$outputDirectory = Split-Path -Parent $OutputPath
if ($outputDirectory -and -not (Test-Path $outputDirectory)) {
    New-Item -ItemType Directory -Path $outputDirectory | Out-Null
}

$lines = @()

$lines += "# Huayan Project State Summary"
$lines += ""
$lines += "> Generated: $(Get-Date -Format \"yyyy-MM-dd HH:mm:ss K\")"
$lines += "> Repository: $Repository"
$lines += ""
$lines += "## latest main"
$lines += ""
$lines += "- SHA: ``$($mainCommit.sha.Substring(0, 12))``"
$lines += "- Message: $($mainCommit.commit.message.Split("`n")[0])"
$lines += ""
$lines += "## Open PRs"
$lines += ""

if ($pullRequests.Count -eq 0) {
    $lines += "No open PRs."
}
else {
    foreach ($pr in $pullRequests) {
        $checks = "unknown"

        if ($pr.statusCheckRollup) {
            $checks = ($pr.statusCheckRollup | ForEach-Object {
                if ($_.conclusion) { $_.conclusion }
                elseif ($_.status) { $_.status }
                else { "unknown" }
            }) -join ", "
        }

        $epic = Get-EpicSuggestion -Title $pr.title

        $lines += "- PR #$($pr.number) | $($pr.title)"
        $lines += "  - branch: ``$($pr.headRefName)``"
        $lines += "  - mergeable: $($pr.mergeable)"
        $lines += "  - checks: $checks"
        $lines += "  - suggested epic: $epic"
    }
}

$lines += ""
$lines += "## Open Issues by Area"
$lines += ""

foreach ($group in ($issueGroups.Keys | Sort-Object)) {
    $lines += "### $group"

    foreach ($issue in $issueGroups[$group]) {
        $epic = Get-EpicSuggestion -Title $issue.title
        $lines += "- Issue #$($issue.number) | $($issue.title) | suggested epic: $epic"
    }

    $lines += ""
}

$lines += "## Workflow Status"
$lines += ""

foreach ($run in $workflowRuns) {
    $lines += "- $($run.workflowName) | branch: $($run.headBranch) | status: $($run.status) | conclusion: $($run.conclusion)"
}

$lines += ""
$lines += "## Branch Lifecycle Summary"
$lines += ""
$lines += "| Branch | Open PR | Ahead | Behind | Merged to main | Stale | Orphan | Recommendation |"
$lines += "|---|---:|---:|---:|---:|---:|---:|---|"

foreach ($branch in ($branchSummaries | Sort-Object Name)) {
    $lines += "| ``$($branch.Name)`` | $($branch.HasOpenPr) | $($branch.AheadBy) | $($branch.BehindBy) | $($branch.IsMergedToMain) | $($branch.IsStale) | $($branch.IsOrphan) | $($branch.Decision) |"
}

$lines += ""
$lines += "### 已合并但未删除的分支"

if ($mergedBranches.Count -eq 0) {
    $lines += "- 未发现。"
}
else {
    foreach ($branch in $mergedBranches) {
        $lines += "- ``$($branch.Name)``：$($branch.Decision)"
    }
}

$lines += ""
$lines += "### 长期未更新分支"

if ($staleBranches.Count -eq 0) {
    $lines += "- 未发现。"
}
else {
    foreach ($branch in $staleBranches) {
        $updated = if ($branch.UpdatedAt) { $branch.UpdatedAt.ToString("yyyy-MM-dd") } else { "unknown" }
        $lines += "- ``$($branch.Name)``：updated=$updated；$($branch.Decision)"
    }
}

$lines += ""
$lines += "### 无 open PR 对应的孤立分支"

if ($orphanBranches.Count -eq 0) {
    $lines += "- 未发现。"
}
else {
    foreach ($branch in $orphanBranches) {
        $lines += "- ``$($branch.Name)``：$($branch.Decision)"
    }
}

$lines += ""
$lines += "## Epic Status Suggestions"
$lines += ""
$lines += "| Epic | Suggested Action |"
$lines += "|---|---|"
$lines += "| DataFlow | Prioritize DataFlow editor/runtime integration reviews |"
$lines += "| EventFlow | Keep EventFlow aligned with RuntimeGraph direction |"
$lines += "| Industrial UI | Reject pure component-library PRs without model visualization |"
$lines += "| CI Governance | Continue automating GitHub-as-source-of-truth workflows |"
$lines += ""
$lines += "## Stale PR Suggestions"
$lines += ""

if ($stalePrs.Count -eq 0) {
    $lines += "No stale PRs detected."
}
else {
    foreach ($pr in $stalePrs) {
        $lines += "- PR #$($pr.number) appears stale. Consider close/rebase/split review."
    }
}

$lines += ""
$lines += "## Stale Issue Suggestions"
$lines += ""

if ($staleIssues.Count -eq 0) {
    $lines += "No stale Issues detected."
}
else {
    foreach ($issue in $staleIssues) {
        $lines += "- Issue #$($issue.number) appears stale. Consider duplicate/close/rewrite review."
    }
}

$lines += ""
$lines += "## PR Batch Review Template"
$lines += ""
$lines += '```text'
$lines += '- PR:'
$lines += '- Branch:'
$lines += '- Compare main: ahead <n> / behind <n>'
$lines += '- CI conclusion:'
$lines += '- GUI host verification:'
$lines += '- Changed files:'
$lines += '- Epic:'
$lines += '- Branch lifecycle:'
$lines += '- Merge decision:'
$lines += '- Reason:'
$lines += '```'

$lines | Set-Content -Path $OutputPath -Encoding UTF8

Write-Host "Project state summary generated: $OutputPath"
