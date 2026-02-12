# Keil工程编译辅助脚本

Write-Host "========================================" -ForegroundColor Cyan
Write-Host "  G474双电机FOC Keil工程编译助手" -ForegroundColor Cyan
Write-Host "========================================" -ForegroundColor Cyan
Write-Host ""

# 工程文件路径
$projectPath = "G474\G474_APP\MDK-ARM\G474.uvprojx"
$fullProjectPath = Join-Path $PSScriptRoot $projectPath

Write-Host "[1/5] 检查工程文件..." -ForegroundColor Yellow
if (Test-Path $fullProjectPath) {
    Write-Host "  ✓ 工程文件存在: $projectPath" -ForegroundColor Green
} else {
    Write-Host "  ✗ 工程文件不存在: $projectPath" -ForegroundColor Red
    exit 1
}

# 查找Keil安装路径
Write-Host ""
Write-Host "[2/5] 查找Keil uVision安装路径..." -ForegroundColor Yellow

$keilPaths = @(
    "C:\Keil_v5\UV4\UV4.exe",
    "C:\Keil\UV4\UV4.exe",
    "C:\Program Files\Keil\UV4\UV4.exe",
    "C:\Program Files (x86)\Keil\UV4\UV4.exe",
    "C:\Keil_v5\UV4\Uv4.exe"
)

$keilExe = $null
foreach ($path in $keilPaths) {
    if (Test-Path $path) {
        $keilExe = $path
        Write-Host "  ✓ 找到Keil: $path" -ForegroundColor Green
        break
    }
}

if (-not $keilExe) {
    Write-Host "  ⚠ 未找到Keil uVision" -ForegroundColor Yellow
    Write-Host "  请手动打开工程文件:" -ForegroundColor Yellow
    Write-Host "  $fullProjectPath" -ForegroundColor Cyan
    
    Write-Host ""
    Write-Host "是否尝试搜索Keil? (可能需要几分钟) [Y/N]" -ForegroundColor Yellow
    $search = Read-Host
    if ($search -eq 'Y' -or $search -eq 'y') {
        Write-Host "  正在搜索C盘..." -ForegroundColor Yellow
        $found = Get-ChildItem "C:\" -Recurse -Filter "UV4.exe" -ErrorAction SilentlyContinue | Select-Object -First 1
        if ($found) {
            $keilExe = $found.FullName
            Write-Host "  ✓ 找到: $keilExe" -ForegroundColor Green
        } else {
            Write-Host "  ✗ 未找到" -ForegroundColor Red
        }
    }
}

# 检查必需的源文件
Write-Host ""
Write-Host "[3/5] 检查BSP驱动文件..." -ForegroundColor Yellow

$requiredFiles = @(
    "G474\G474_APP\Core\Src\bsp_adc.c",
    "G474\G474_APP\Core\Src\bsp_hrtim.c",
    "G474\G474_APP\Core\Src\bsp_mt6825.c",
    "G474\G474_APP\Core\Src\bsp_ws2812.c",
    "G474\G474_APP\Core\Src\foc_control.c",
    "G474\G474_APP\Core\Src\motor_manager.c",
    "G474\G474_APP\Core\Src\app_main.c"
)

$allFilesExist = $true
foreach ($file in $requiredFiles) {
    $fullPath = Join-Path $PSScriptRoot $file
    if (Test-Path $fullPath) {
        Write-Host "  ✓ $file" -ForegroundColor Green
    } else {
        Write-Host "  ✗ $file (缺失!)" -ForegroundColor Red
        $allFilesExist = $false
    }
}

if (-not $allFilesExist) {
    Write-Host ""
    Write-Host "  ⚠ 部分文件缺失，请检查文件生成是否完整" -ForegroundColor Red
    exit 1
}

# 显示编译前提示
Write-Host ""
Write-Host "[4/5] 编译前检查清单..." -ForegroundColor Yellow
Write-Host "  [ ] 1. 在Keil中添加所有.c文件到工程" -ForegroundColor White
Write-Host "  [ ] 2. 修改main.c添加回调函数" -ForegroundColor White
Write-Host "  [ ] 3. 检查Include路径包含Core/Inc" -ForegroundColor White
Write-Host "  [ ] 4. 优化级别设置为-O1或-O2" -ForegroundColor White
Write-Host "  [ ] 5. 使能浮点单元（FPU）" -ForegroundColor White
Write-Host ""
Write-Host "  详细步骤请参考: COMPILE_GUIDE.md" -ForegroundColor Cyan

# 打开工程
Write-Host ""
Write-Host "[5/5] 打开Keil工程..." -ForegroundColor Yellow

if ($keilExe) {
    Write-Host "  正在启动Keil uVision..." -ForegroundColor Green
    Start-Process -FilePath $keilExe -ArgumentList $fullProjectPath
    Write-Host "  ✓ 工程已打开" -ForegroundColor Green
} else {
    Write-Host "  请手动打开工程文件:" -ForegroundColor Yellow
    Write-Host "  $fullProjectPath" -ForegroundColor Cyan
    
    # 尝试用默认程序打开
    Write-Host ""
    Write-Host "是否使用默认程序打开工程文件? [Y/N]" -ForegroundColor Yellow
    $openDefault = Read-Host
    if ($openDefault -eq 'Y' -or $openDefault -eq 'y') {
        Start-Process $fullProjectPath
    }
}

Write-Host ""
Write-Host "========================================" -ForegroundColor Cyan
Write-Host "  准备完成！" -ForegroundColor Cyan
Write-Host "========================================" -ForegroundColor Cyan
Write-Host ""
Write-Host "下一步操作:" -ForegroundColor Green
Write-Host "1. 在Keil中添加7个.c文件（见COMPILE_GUIDE.md）" -ForegroundColor White
Write-Host "2. 修改main.c（复制main_integration_guide.c内容）" -ForegroundColor White
Write-Host "3. 点击编译按钮 (F7)" -ForegroundColor White
Write-Host "4. 检查编译输出，修复错误" -ForegroundColor White
Write-Host "5. 烧录程序到STM32G474" -ForegroundColor White
Write-Host ""
Write-Host "详细文档:" -ForegroundColor Cyan
Write-Host "  - COMPILE_GUIDE.md    (compile guide)" -ForegroundColor White
Write-Host "  - CODE_VERIFICATION.md (code check)" -ForegroundColor White
Write-Host "  - TIMING_DIAGRAM.md   (timing)" -ForegroundColor White
Write-Host ""
