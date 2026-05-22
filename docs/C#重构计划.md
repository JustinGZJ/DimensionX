# DimensionX C#重构计划

## 🎯 项目概述

将现有的Qt C++ LED检测系统重构为C# WPF应用，保持功能完整性的同时提升开发效率和可维护性。

---

## 📊 技术栈迁移方案

### 1. UI框架迁移

#### 当前: Qt 6.7 Widgets
#### 目标: WPF + ModernWPF

**优势**:
- 原生C#支持
- 丰富的MVVM框架
- 更好的数据绑定
- 现代化UI设计

**关键组件映射**:
```csharp
// Qt → WPF 对照
QMainWindow → MainWindow
QDialog → Window/Dialog
QTableWidget → DataGrid
QGraphicsView → Canvas/InkCanvas
QTimer → DispatcherTimer
QThread → Task/BackgroundWorker
```

### 2. 视觉处理库迁移

#### OpenCV迁移
```csharp
// 当前: C++ OpenCV
Mat image = imread("test.jpg");

// 目标: OpenCVSharp
using OpenCvSharp;
Mat image = Cv2.ImRead("test.jpg");
```

#### AI推理迁移
```csharp
// 当前: VinoRT C++
Detection result = DetectionInfer.Infer(image);

// 目标: OpenVINO C# API
using OpenVINO;
using var core = new Core();
var model = core.ReadModel("model.onnx");
var compiledModel = core.CompileModel(model, "CPU");
var inferRequest = compiledModel.CreateInferRequest();
```

### 3. PLC通信重构

#### MC协议C#实现
```csharp
public class MCProtocolClient
{
    private Socket _socket;
    private byte[] _frameTemplate = { 0x50, 0x00, 0x00, 0xFF, 0x03, 0xFF, 0x00, 0x00 };
    
    public async Task<MCResponse> ReadDeviceAsync(string device, int points)
    {
        var frame = BuildReadFrame(device, points);
        await _socket.SendAsync(frame);
        var response = await ReceiveResponseAsync();
        return ParseResponse(response);
    }
}
```

---

## 🏗️ 项目架构设计

### 解决方案结构
```
DimensionX.sln
├── DimensionX.UI/              # WPF用户界面
│   ├── Views/                  # 视图
│   ├── ViewModels/             # 视图模型
│   ├── Controls/               # 自定义控件
│   └── Converters/             # 值转换器
├── DimensionX.Core/            # 核心业务逻辑
│   ├── Models/                 # 数据模型
│   ├── Services/               # 业务服务
│   └── Interfaces/             # 接口定义
├── DimensionX.Vision/          # 视觉检测引擎
│   ├── Detection/              # 目标检测
│   ├── Measurement/            # 测量算法
│   └── Calibration/            # 标定功能
├── DimensionX.PLC/             # PLC通信模块
│   ├── MCProtocol/             # MC协议实现
│   ├── Drivers/                # PLC驱动
│   └── DataMapping/            # 数据映射
├── DimensionX.Hardware/        # 硬件控制
│   ├── Camera/                 # 相机控制
│   ├── Lighting/               # 光源控制
│   └── Motion/                 # 运动控制
├── DimensionX.AI/              # AI推理引擎
│   ├── Inference/              # 推理引擎
│   ├── Models/                 # 模型管理
│   └── Preprocessing/          # 预处理
├── DimensionX.CAD/             # CAD文件处理
│   ├── DXF/                    # DXF文件解析
│   ├── Rendering/              # CAD渲染
│   └── Layers/                 # 层级管理
└── DimensionX.Common/          # 公共组件
    ├── Config/                 # 配置管理
    ├── Logging/                # 日志系统
    ├── Extensions/             # 扩展方法
    └── Utilities/              # 工具类
```

---

## 🔧 核心组件重构

### 1. 配置管理系统

#### 当前: MSerials JSON配置
#### 目标: IConfiguration + Options Pattern

```csharp
// 配置模型
public class DetectionConfig
{
    public int ChannelIndex { get; set; }
    public VoltageConfig Voltage { get; set; }
    public CurrentConfig Current { get; set; }
    public CCTConfig CCT { get; set; }
}

// 配置服务
public class ConfigService : IConfigService
{
    private readonly IConfiguration _config;
    
    public DetectionConfig GetDetectionConfig(int channel)
    {
        return _config.GetSection($"Channels:{channel}").Get<DetectionConfig>();
    }
    
    public void SaveDetectionConfig(int channel, DetectionConfig config)
    {
        // 保存到JSON文件
        var json = JsonSerializer.Serialize(config);
        File.WriteAllText($"./conf/channel_{channel}/settings.json", json);
    }
}
```

### 2. 多线程架构重构

#### 当前: QThread
#### 目标: Task + async/await

```csharp
public class CameraService : ICameraService
{
    private readonly SemaphoreSlim _semaphore;
    private readonly BlockingCollection<ImageCaptureTask> _taskQueue;
    
    public async Task<Mat> CaptureImageAsync(int cameraIndex)
    {
        return await Task.Run(() =>
        {
            // 相机图像采集逻辑
            return CaptureFromCamera(cameraIndex);
        });
    }
    
    public async Task StartContinuousCaptureAsync(int cameraIndex, 
        Action<Mat> imageCallback)
    {
        await Task.Run(async () =>
        {
            while (!_cancellationToken.IsCancellationRequested)
            {
                var image = await CaptureImageAsync(cameraIndex);
                imageCallback?.Invoke(image);
                await Task.Delay(20); // 50fps
            }
        }, _cancellationToken);
    }
}
```

### 3. 视觉检测引擎

```csharp
public class DetectionEngine : IDetectionEngine
{
    private readonly IInferenceService _inferenceService;
    private readonly ICCTCalculator _cctCalculator;
    
    public async Task<DetectionResult> DetectLedsAsync(Mat image, 
        List<DetectionPoint> points)
    {
        var results = new List<LedResult>();
        
        foreach (var point in points)
        {
            var roi = ExtractROI(image, point.Region);
            var detection = await _inferenceService.InferAsync(roi);
            var cct = _cctCalculator.CalculateCCT(roi);
            
            results.Add(new LedResult
            {
                Position = point.Center,
                Confidence = detection.Confidence,
                CCT = cct,
                IsDefective = !IsWithinTolerance(cct, point.CCTTarget, point.Tolerance)
            });
        }
        
        return new DetectionResult { Leds = results };
    }
}
```

---

## 📋 实施计划

### Phase 1: 基础架构搭建 (2-3周)

#### Week 1: 项目初始化
- [ ] 创建解决方案结构
- [ ] 搭建基础项目框架
- [ ] 配置依赖注入容器
- [ ] 实现日志系统

#### Week 2: 核心接口定义
- [ ] 定义硬件接口
- [ ] 定义视觉检测接口
- [ ] 定义PLC通信接口
- [ ] 定义配置管理接口

#### Week 3: 基础服务实现
- [ ] 实现配置服务
- [ ] 实现文件服务
- [ ] 实现事件总线
- [ ] 单元测试框架搭建

### Phase 2: 硬件层重构 (3-4周)

#### Week 4-5: 相机控制
```csharp
// 相机接口
public interface ICameraService
{
    Task<bool> ConnectAsync(int cameraIndex);
    Task<Mat> CaptureImageAsync(int cameraIndex);
    Task DisconnectAsync(int cameraIndex);
    event EventHandler<ImageCapturedEventArgs> ImageCaptured;
}

// 大恒相机实现
public class DahengCameraService : ICameraService
{
    // 封装DimensionCamera.dll
    [DllImport("DimensionCamera.dll")]
    private static extern bool GrabImage(IntPtr handle, ref Mat image);
}
```

#### Week 6: PLC通信
- [ ] MC协议C#实现
- [ ] PLC连接管理
- [ ] 数据读写服务
- [ ] 心跳监控

#### Week 7: 光源控制
- [ ] DC电源控制
- [ ] 亮度调节
- [ ] 状态监控

### Phase 3: 视觉算法重构 (4-5周)

#### Week 8-9: AI推理引擎
```csharp
public class OpenVINOInferenceService : IInferenceService
{
    private readonly Core _core;
    private readonly CompiledModel _compiledModel;
    
    public async Task<DetectionResult> InferAsync(Mat image)
    {
        // 预处理
        var input = PreprocessImage(image);
        
        // 推理
        var inferRequest = _compiledModel.CreateInferRequest();
        inferRequest.SetInputTensor(input);
        await Task.Run(() => inferRequest.Infer());
        
        // 后处理
        return PostprocessResults(inferRequest);
    }
}
```

#### Week 10-11: 色温计算
- [ ] RGB到CCT转换算法
- [ ] 亮度计算
- [ ] 环形区域采样
- [ ] 统计分析算法

#### Week 12: 缺陷检测
- [ ] 漏光检测算法
- [ ] 亮度均匀性检测
- [ ] 形状缺陷检测

### Phase 4: UI层重构 (3-4周)

#### Week 13-14: 主界面
```csharp
public class MainViewModel : ViewModelBase
{
    private readonly IDetectionEngine _detectionEngine;
    private readonly ICameraService _cameraService;
    
    public ObservableCollection<DetectionResult> DetectionResults { get; }
    public ICommand StartDetectionCommand { get; }
    public ICommand StopDetectionCommand { get; }
    
    private async Task StartDetectionAsync()
    {
        IsDetecting = true;
        var image = await _cameraService.CaptureImageAsync(SelectedChannel);
        var result = await _detectionEngine.DetectLedsAsync(image, DetectionPoints);
        
        DetectionResults.Clear();
        foreach (var led in result.Leds)
        {
            DetectionResults.Add(led);
        }
        
        IsDetecting = false;
    }
}
```

#### Week 15: 配置界面
- [ ] 参数配置UI
- [ ] 配方管理界面
- [ ] 色温配置界面

#### Week 16: CAD显示界面
- [ ] DXF文件显示
- [ ] 点位编辑功能
- [ ] 层级管理界面

### Phase 5: 集成测试与优化 (2-3周)

#### Week 17-18: 系统集成
- [ ] 端到端测试
- [ ] 性能优化
- [ ] 内存泄漏检查

#### Week 19: 部署准备
- [ ] 安装包制作
- [ ] 部署文档
- [ ] 用户手册

---

## 🎯 关键技术决策

### 1. UI框架选择: WPF + ModernWPF
**优势**:
- 成熟的MVVM支持
- 丰富的第三方控件
- 良好的性能表现
- 微软官方支持

### 2. 依赖注入: Microsoft.Extensions.DependencyInjection
**优势**:
- 官方支持
- 与.NET Core生态集成
- 生命周期管理
- 便于单元测试

### 3. 配置管理: Microsoft.Extensions.Configuration
**优势**:
- 支持多种配置源
- 强类型配置
- 热重载支持
- 环境变量支持

### 4. 日志系统: Serilog
**优势**:
- 结构化日志
- 多种输出目标
- 高性能
- 丰富的接收器

---

## ⚠️ 风险评估与应对

### 高风险项

#### 1. 大恒相机SDK兼容性
**风险**: DimensionCamera.dll可能不兼容C#
**应对**: 
- 创建C++/CLI包装层
- 评估替代相机SDK
- 考虑USB3 Vision标准

#### 2. 性能要求
**风险**: C#性能可能不如C++
**应对**:
- 使用Span<T>和Memory<T>优化内存
- 关键算法使用Unsafe代码
- 异步编程提高响应性
- 性能基准测试

#### 3. Halcon.NET许可
**风险**: Halcon.NET许可费用
**应对**:
- 评估OpenCV替代方案
- 考虑其他机器视觉库
- 分阶段迁移

### 中风险项

#### 1. PLC通信稳定性
**风险**: 自实现MC协议可能不稳定
**应对**:
- 充分测试协议实现
- 保留原C++实现作为备选
- 增加重连机制

#### 2. CAD文件处理
**风险**: DXF文件解析复杂
**应对**:
- 使用成熟的NetDXF库
- 分步验证解析结果
- 保持与原系统兼容

---

## 📈 预期收益

### 开发效率提升
- **代码量减少30%**: C#语法更简洁
- **调试效率提升50%**: Visual Studio调试器支持
- **UI开发速度提升40%**: WPF数据绑定

### 维护性改善
- **代码可读性**: 强类型系统
- **重构安全性**: 编译时检查
- **测试覆盖率**: 更好的单元测试支持

### 扩展性增强
- **插件架构**: 更容易实现
- **配置灵活性**: JSON配置系统
- **部署便利性**: ClickOnce部署

---

## 🚀 下一步行动

1. **技术验证** (1周)
   - 验证OpenVINO C# API
   - 测试大恒相机C#调用
   - 评估NetDXF功能

2. **原型开发** (2周)
   - 开发最小可行原型
   - 验证核心算法性能
   - 确认技术路线可行性

3. **详细设计** (1周)
   - 完善架构设计
   - 制定编码规范
   - 设计测试策略

---

**更新日期**: 2025-12-31  
**预计工期**: 19周 (约5个月)  
**团队规模**: 2-3人  
**成功指标**: 功能完整，性能不低于原系统90%
