param(
    [Parameter(Mandatory = $true, ValueFromRemainingArguments = $true)]
    [string[]]$ChangedPaths
)

# 根据改动路径推导直接关联测试。规则来源：.codebuddy/rules/testing-proportionality.md
# 输出 CTest -R 正则；没有匹配时返回空串并要求按决策表升级覆盖范围。
$map = @(
    @{ Pattern = 'HyContextTree|projectModel|modelDefinition|ModelWorkspace'; Test = 'Designer\.Shell\.(IndustrialModelWorkspace|ModelDiscoverability|DomainNavigation)' },
    @{ Pattern = 'HyDesignerShell|DesignerIntents|navigation|Dock'; Test = 'Designer\.Shell\.(DomainNavigation|RouteContract|PageMatrix|AuthoritySession)' },
    @{ Pattern = 'UiCanvas|canvas|Canvas'; Test = 'Designer\.Shell\.(UiCanvasJourney|CanvasFidelity|CanvasInsertContract|PlacementRoundtrip)' },
    @{ Pattern = 'Inspector|PropertyPanel|BindingEditor'; Test = 'Designer\.Shell\.(InspectorEdit|InspectorStaleSelection|InspectorSyntheticInput|BindingLifecycle)' },
    @{ Pattern = 'Template|template'; Test = 'Designer\.Shell\.(TemplateInstantiation|BlankNonPumpJourney|FirstuseFlow)' },
    @{ Pattern = 'Save|Restore|ProjectSettings|Persistence|Controller'; Test = 'Designer\.(Persistence|Shell)\.(SaveRestore|ProjectSession|StateContract|ProjectSettingsContract|BindingMergeFidelity|SessionContamination)' },
    @{ Pattern = 'Tag|DataSource|Mqtt|mqtt|dataSource'; Test = 'Designer\.(Shell|Persistence)\.(MemberDataSourceFlow|MemberMqttSourceFlow|DataWorkspaceLoop|TagsConvergence)' },
    @{ Pattern = 'HyTokens|DesignSystem|designsystem|tokens'; Test = 'Designer\.DesignSystem\.(StateMatrix|ModuleCheck|Evidence)|script-test_(token_migrate|qml_style_scatter_equivalence)' },
    @{ Pattern = '\.qml$'; Test = 'script-test_(qml_lint|qml_module_uri|qml_module_dup_types|qml_source_boundary)' },
    @{ Pattern = 'WelcomePage|FirstUse|firstuse'; Test = 'Designer\.Shell\.(FirstuseFlow|BlankNonPumpJourney)' },
    @{ Pattern = 'CMakeLists\.txt|\.cmake$'; Test = 'script-test_(preset_parse|build_failure_report|single_build_entry|gate_inventory)' },
    @{ Pattern = 'RuntimePackage|runtime.package|runtimePackage'; Test = 'Designer\.Persistence\.(ProductionFlow|PumpSample)|hy_v0_2_minimal_runtime_flow_test' }
)

$patterns = @()
foreach ($p in $ChangedPaths) {
    $norm = $p -replace '\\','/'
    $matched = @()
    foreach ($entry in $map) {
        if ($norm -match $entry.Pattern) {
            $matched += $entry.Test
        }
    }
    # 每个改动路径只取最具体的 1–2 个测试组，避免"全跑更保险"退化。
    # 通用 .qml 规则作为 fallback，仅当没有更具体规则命中时使用。
    $specific = $matched | Where-Object { $_ -notmatch 'qml_lint|qml_module_uri' }
    if ($specific.Count -gt 0) {
        $patterns += ($specific | Select-Object -First 1)
    } elseif ($matched.Count -gt 0) {
        $patterns += ($matched | Select-Object -First 1)
    }
}

$unique = $patterns | Sort-Object -Unique
if ($unique.Count -eq 0) {
    Write-Output ''
    Write-Warning "No related-test rule matched: $($ChangedPaths -join ', '). Use decision table: build + the single closest CTest by name, or escalate per risk row."
} else {
    Write-Output ($unique -join '|')
}
