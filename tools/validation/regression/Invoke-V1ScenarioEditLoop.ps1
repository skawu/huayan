param (
    [string]$ScenarioPath = "examples/projects/v1/pump-station-monitoring.huayan.json",
    [string]$OutputPath = "build/validation/scenario-edit-loop"
)

# 确保输出目录存在
New-Item -ItemType Directory -Path $OutputPath -Force

# 清理旧的构建目录
Write-Host "清理旧的构建目录..."
Remove-Item -Path "build" -Recurse -Force -ErrorAction SilentlyContinue

# 配置构建
Write-Host "配置构建..."
$env:Path += ";C:\Qt\Tools\mingw1310_64\bin"
$env:Qt6_DIR = "C:\Qt\6.8.3\mingw_64"
cmake -B build -S . -G "MinGW Makefiles" -DCMAKE_PREFIX_PATH="C:\Qt\6.8.3\mingw_64" -DCMAKE_MAKE_PROGRAM="C:\Qt\Tools\mingw1310_64\bin\mingw32-make.exe"

if ($LASTEXITCODE -ne 0) {
    Write-Host "配置构建失败！" -ForegroundColor Red
    exit 1
}

# 构建项目
Write-Host "构建项目..."
cmake --build build

if ($LASTEXITCODE -ne 0) {
    Write-Host "构建项目失败！" -ForegroundColor Red
    exit 1
}

# 安装项目
Write-Host "安装项目..."
cmake --install build

if ($LASTEXITCODE -ne 0) {
    Write-Host "安装项目失败！" -ForegroundColor Red
    exit 1
}

# 准备测试场景
$scenarioFullPath = Join-Path -Path (Get-Location) -ChildPath $ScenarioPath
$outputProjectPath = Join-Path -Path $OutputPath -ChildPath "edited-scenario.huayan.json"

if (-not (Test-Path $scenarioFullPath)) {
    Write-Host "场景文件不存在：$scenarioFullPath" -ForegroundColor Red
    exit 1
}

# 使用 Designer 自动化打开并保存场景
Write-Host "使用 Designer 自动化打开并保存场景..."
& "build/install/bin/SCADADesigner.exe" --automation-open "$scenarioFullPath" --automation-save "$outputProjectPath"

if ($LASTEXITCODE -ne 0) {
    Write-Host "Designer 自动化操作失败！" -ForegroundColor Red
    exit 1
}

# 检查保存产物结构
Write-Host "检查保存产物结构..."
if (Test-Path $outputProjectPath) {
    $projectContent = Get-Content $outputProjectPath -Raw | ConvertFrom-Json
    
    # 检查必要字段
    $requiredFields = @("documentVersion", "documentType", "project")
    $projectRequiredFields = @("projectId", "name", "entryPageId", "schemaVersion", "tags", "pages")
    
    $allFieldsPresent = $true
    
    foreach ($field in $requiredFields) {
        if (-not $projectContent.PSObject.Properties.Name -contains $field) {
            Write-Host "缺少必要字段：$field" -ForegroundColor Red
            $allFieldsPresent = $false
        }
    }
    
    if ($projectContent.PSObject.Properties.Name -contains "project") {
        foreach ($field in $projectRequiredFields) {
            if (-not $projectContent.project.PSObject.Properties.Name -contains $field) {
                Write-Host "项目缺少必要字段：$field" -ForegroundColor Red
                $allFieldsPresent = $false
            }
        }
        
        # 检查 pages 字段
        if ($projectContent.project.PSObject.Properties.Name -contains "pages") {
            if ($projectContent.project.pages.Count -eq 0) {
                Write-Host "项目没有页面" -ForegroundColor Red
                $allFieldsPresent = $false
            }
        }
        
        # 检查 tags 字段
        if ($projectContent.project.PSObject.Properties.Name -contains "tags") {
            if ($projectContent.project.tags.Count -eq 0) {
                Write-Host "项目没有标签" -ForegroundColor Yellow
            }
        }
    }
    
    if ($allFieldsPresent) {
        Write-Host "保存产物结构检查通过！" -ForegroundColor Green
    } else {
        Write-Host "保存产物结构检查失败！" -ForegroundColor Red
        exit 1
    }
} else {
    Write-Host "保存产物不存在：$outputProjectPath" -ForegroundColor Red
    exit 1
}

# 使用 Runtime 加载保存产物
Write-Host "使用 Runtime 加载保存产物..."
& "build/install/bin/SCADARuntime.exe" --project "$outputProjectPath"

if ($LASTEXITCODE -ne 0) {
    Write-Host "Runtime 加载保存产物失败！" -ForegroundColor Red
    exit 1
} else {
    Write-Host "Runtime 加载保存产物成功！" -ForegroundColor Green
}

# 输出验证摘要
Write-Host "`n验证摘要：" -ForegroundColor Cyan
Write-Host "=============================================="
Write-Host "场景文件：$ScenarioPath"
Write-Host "输出路径：$outputProjectPath"
Write-Host "配置构建：成功"
Write-Host "构建项目：成功"
Write-Host "安装项目：成功"
Write-Host "Designer 操作：成功"
Write-Host "保存产物结构：成功"
Write-Host "Runtime 加载：成功"
Write-Host "=============================================="
Write-Host "场景编辑闭环验证通过！" -ForegroundColor Green