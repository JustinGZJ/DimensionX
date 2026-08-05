#include "pch.h"
#include "machine.h"
#include "wrapmat.h"
#include "formdxffile.h"
#include "formdxffilectrlpannel.h"
#include "dialogdxffileparameter.h"
#include "ui_formdxffile.h"
#include "cvalgrothim.h"



#if 1
#define COLOR_GREEN "color: black; background-color: #18FF18; font-size:20px; font-weight:bold;"
#define STR_OK(i) QString("C\nH\n"+QString::number(1+i)+"\nO\nK")

#define COLOR_YELLOW "color: black;background-color: #FFFF18; font-size:20px; font-weight:bold;"
#define STR_NONE(i) QString("C\nH\n"+QString::number(1+i))

#define COLOR_RED "color: black;background-color: #FF1818; font-size:20px; font-weight:bold;"
#define STR_NG(i) QString("C\nH\n"+QString::number(1+i)+"\nN\nG")
#endif


const int LabelWidth = 450;
int CurrentSeletion = 0;
void changeCurrentView(int* b)
{
    CurrentSeletion = *b;
    qDebug() <<  CurrentSeletion ;
}

int FormDxfFile::getCurrentViewIdx()
{
    return CurrentSeletion;
}

FormDxfFile::FormDxfFile(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::FormDxfFile)
{
    ui->setupUi(this);
    //init the display of cad
    layout = new QGridLayout();

    //pannel
    ctrlPannel = new FormDxfFileCtrlPannel();
    layout->addWidget(ctrlPannel,0,0,1,1);


#ifdef USE_LABEL_DISP
    showResult = new QLabel();
    layout->addWidget(showResult,1,0,1,1);
    showResult->setAlignment(Qt::AlignCenter);

    ctrlPannel->setFixedWidth(LabelWidth);
    showResult->setFixedWidth(LabelWidth);
#else
    showResult = new HALLabel();
    layout->addWidget(showResult,1,0,1,1);
    ctrlPannel->setFixedWidth(350);
    showResult->setFixedWidth(350);
    showResult->Init();
#endif

    //image
    for(int i = 0; i < 2; i++)
    {
        stackedWidgets.push_back(new QStackedWidget());
        canvasViews.push_back(new CanvasView(nullptr));
        deviceSences.push_back(new DeviceSence());

        deviceSences.back()->setBackgroundBrush(QBrush(QColor(0,0,0)));
        canvasViews.back()->setInteractive(true);
        canvasViews.back()->setScene(deviceSences.back());
        canvasViews.back()->setRenderHints(QPainter::SmoothPixmapTransform);
        canvasViews.back()->show();

        stackedWidgets.back()->insertWidget(0,canvasViews.back());
        stackedWidgets.back()->setCurrentIndex(0);

        Result[i] = new QLabel();
        Result[i]->setFixedWidth(18);
        setLabelResult(STR_NONE(i),COLOR_YELLOW,i);

        // Result[i]->setStyleSheet("background-color: green; font-size:20px; font-weight:bold;");
        //QString Content = "C\nH\n"+QString::number(1+i)+"\nO\nK";
        // Result[i]->setText(Content);

#define OCCUROWS 1
        int ReIdx = 1-i;
        //仅仅改变位置，不能该表其他地方
        //0行 1 列 占用 1行 1列
#if 0
        QPushButton *button = new QPushButton("D\nx\nf\n \nF\ni\nl\ne");
        connect(button, &QPushButton::clicked, [=](){
            int mapIdx = i;
            QString fileName = QFileDialog::getOpenFileName(nullptr, tr("Load File"), "", tr("DXF Files (*.dxf *dwg *cwg)"));
            auto res = readFile(fileName, mapIdx, true);
            if(res)updatePath(mapIdx);
        });
#endif

        layout->addWidget(Result[i],ReIdx,1,OCCUROWS,1);
        layout->addWidget(stackedWidgets.back(),ReIdx,2,OCCUROWS,1);
        canvasViews.back()->setUID(i);
        connect(canvasViews.back(), &CanvasView::activated,[=](int cur){
            CurrentSeletion = cur;
            QString Str = tr("CH")+QString::number(cur+1) + tr(" Dxf File");
            ctrlPannel->setEditText(Str);
            updateMapTable(cur, true, false);
        });

        const int VIEWIDX = canvasViews.size()-1;
        connect(canvasViews[VIEWIDX], &CanvasView::itemActivated,[=](int phase, UserItemInfo uii){
            (void)phase;
            int idx = uii.redirectIndex;
            qDebug() << "source " << uii.source << " size "<<canvasViews.back()->SortedItem.size();
            int mapIdx = -1;
            try{
                if(-1==mapIdx){
                    mapIdx = canvasViews[VIEWIDX]->SortedItem.at(idx)->data(USERINFO_MAPIDX).toInt();
                }
                if(0!=mapIdx){
                    mapIdx = 1;
                }

                if(Qt::LeftButton == uii.source){
                    auto x = canvasViews[VIEWIDX]->SortedItem.at(idx)->data(USERINFO_POINTXOFFSET).toDouble();
                    auto y = canvasViews[VIEWIDX]->SortedItem.at(idx)->data(USERINFO_POINTYOFFSET).toDouble();
                    QString Str = tr("map ") + QString::number(1 + mapIdx) + tr(" has been clicked point ") + QString::number(1+idx) + " X:" + QString::number(x) + " Y:" + QString::number(y);
                    if(!Machine::Ins()->ResultInfoBuffer[mapIdx].at(idx).Image.empty())
                    {
                        DispImage(Machine::Ins()->ResultInfoBuffer[mapIdx].at(idx),mapIdx);
                        QString TimeStamp = "trigger " + QString::number(Machine::Ins()->ResultInfoBuffer[mapIdx].at(idx).timeStampEvt);
                        QString TimeStampSnap = " Snap " + QString::number(Machine::Ins()->ResultInfoBuffer[mapIdx].at(idx).timeStampSnap);
                        auto result = TimeStamp + TimeStampSnap + canvasViews[VIEWIDX]->SortedItem.at(idx)->data(USERINFO_ERRORINFO).toString();
                        Str += result;
                    }
                    else
                    {
                        Str += tr( " and no image in this point");
                    }
                    FormHistory::Ins()->addInfo(Str);
                }
                else if(Qt::RightButton == uii.source){
                    if(!Machine::Ins()->ResultInfoBuffer[mapIdx].at(idx).Image.empty())
                    {
                        QString Str = tr("map ") + QString::number(1 + mapIdx) + tr(" has been clicked right button ");
                        DispImage(Machine::Ins()->ResultInfoBuffer[mapIdx].at(idx),mapIdx);
                        auto result = " " + canvasViews[VIEWIDX]->SortedItem.at(idx)->data(USERINFO_ERRORINFO).toString();
                        Str += result;
                        //如何弹出窗口并保存图片   Machine::Ins()->ResultInfoBuffer[mapIdx].at(idx).Image
                        QString defaultPath = "./data";
                        char msg[32];
                        sprintf_s(msg, "%c_", 'A' + mapIdx);
                        QString fileName = QString::fromStdString(msg) + QDateTime::currentDateTime().toString("yyyyMMdd_hhmmss") + ".jpg";
                        QString filePath = QFileDialog::getSaveFileName(this, tr("Save Image"), defaultPath + "/" + fileName, tr("Images (*.jpg)"));
                        if (!filePath.isEmpty()) {
                            cv::imwrite(filePath.toStdString(), Machine::Ins()->ResultInfoBuffer[mapIdx].at(idx).Image);
                        }
                        FormHistory::Ins()->addInfo(Str);
                    }
                }
            }catch(std::exception & e)
            {
                qDebug() << e.what();
                (void)e;
            }
        });
    }



    setLayout(layout);
    connect(ctrlPannel, &FormDxfFileCtrlPannel::pushButton_EditPara, [=](){
        auto mapIdx = CurrentSeletion;
        QString fileName = QFileDialog::getOpenFileName(nullptr, tr("Load File"), "", tr("DXF Files (*.dxf *dwg *cwg)"));
        auto res = readFile(fileName, mapIdx, true);
        if(res)updatePath(mapIdx);
    });
    
    isInit = true;
    connect(ctrlPannel->formCCT, &FormCCT::changeParameter, [=](std::vector<LayerInfo> infos, int mapIdx){
        //获取到更新
        //CH1,  layer:CCT,Sigma , layer:CCT,Sigma
        //for example
        //QString StrLayerInfo;
        QString StrLayerInfo;
        for (const auto& info : infos) {
            StrLayerInfo += QString("Layer: %1, CCT: %2, Sigma: %3; ")
                                .arg(info.LayerName)
                                .arg(info.CCT)
                                .arg(info.Sigma);
        }
        
        if(false == isInit){
            SetSettingS(KEY_MAPINFO(mapIdx), StrLayerInfo);
                    // QString Err = GetSettingS(KEY_MAPINFO(0));
                    // FormHistory::Ins()->addInfo(Err);
        }
        //100 equal 10 seconds
        //DelaySaveCnt = 20;
    });

    //写得很烂，这个有一个bug，就是初始化界面后，需要载入dxf文件，但是没有载入完毕就进行保存，数据会变调
    connect(ctrlPannel,&FormDxfFileCtrlPannel::pushButton_SaveCCT, [=](){
        if(false == isInit){
            MSerials::SaveSettingData();
            FormHistory::Ins()->addInfo(tr("保存色温 save cct"));
            updateMapTable(0, true);
            updateMapTable(1, true);
        }
        else{
            FormHistory::Ins()->addInfo(tr("请稍后保存cct， wait for a moment to save cct"));
        }
    });

    timer.setInterval(100);
    connect(&timer,&QTimer::timeout,[=](){

        if(DelaySaveCnt > 0){
            DelaySaveCnt--;
            if(1>=DelaySaveCnt){
                isInit = false;
            }
        }

        //防止切换上一个隐藏起来
        static bool isV = true;
        auto &  CurPtIdx = Machine::Ins()->CurrentPointIndex;
        if(CurPointBak.size() != Machine::Ins()->CurrentPointIndex.size() ){
            CurPointBak = Machine::Ins()->CurrentPointIndex;
        }
        isV= !isV;
        for(int i = 0 ;i < 2; i++){
            try{
                if(false == isV){
                    canvasViews.at(i)->SortedItem.at(CurPtIdx.at(i))->hide();
                    CurPointBak.at(i)=CurPtIdx.at(i);
                }
                else
                {
                    canvasViews.at(i)->SortedItem.at(CurPointBak.at(i))->show();
                }
                canvasViews.at(i)->viewport()->update();
            }catch(std::out_of_range & e)
            {
                (void)e;
            }



            static std::vector<int> resultBak;
            if(resultBak.size() != WrapMat::CameraResults().size()){
                resultBak = WrapMat::CameraResults();
            }
            try{
                if(resultBak.at(i) != WrapMat::CameraResults().at(i))      {
                    resultBak.at(i) = WrapMat::CameraResults().at(i);
                 //   qDebug() << " camera idx " << (1+i) << " result " << WrapMat::CameraResults().at(i) ;
                    if(0==WrapMat::CameraResults().at(i)){
                        setLabelResult(STR_NONE(i), COLOR_YELLOW, i);
                    }
                    else if(HAS_MASK(WrapMat::CameraResults().at(i), WrapMat::RESULT::NG)){
                        setLabelResult(STR_NG(i), COLOR_RED, i);
                    }
                    else{
                        setLabelResult(STR_OK(i), COLOR_GREEN, i);
                    }
                }
            }
            catch(std::out_of_range & e){
                (void)e;
            }


        }
    });
    timer.start();
    
}


// Mat 转换成 QImage
QImage MatToQImage(const cv::Mat &inMat)
{
    using namespace cv;
    switch (inMat.type())
    {
    case CV_8UC4:		// 8-bit, 4 channel
    {
        QImage image(inMat.data,
                     inMat.cols, inMat.rows,
                     static_cast<int>(inMat.step),
                     QImage::Format_ARGB32);

        return image;
    }

    case CV_8UC3:		// 8-bit, 3 channel
    {
        QImage image(inMat.data,
                     inMat.cols, inMat.rows,
                     static_cast<int>(inMat.step),
                     QImage::Format_RGB888);

        return image.rgbSwapped();
    }


    case CV_8UC1:// 8-bit, 1 channel
    {
#if QT_VERSION >= QT_VERSION_CHECK(5, 5, 0)
        QImage image(inMat.data,
                     inMat.cols, inMat.rows,
                     static_cast<int>(inMat.step),
                     QImage::Format_Grayscale8); //Format_Alpha8 and Format_Grayscale8 were added in Qt 5.5
#else
        static QVector<QRgb>  sColorTable;

        // only create our color table the first time
        if (sColorTable.isEmpty())
        {
            sColorTable.resize(256);

            for (int i = 0; i < 256; ++i)
            {
                sColorTable[i] = qRgb(i, i, i);
            }
        }

        QImage image(inMat.data,
                     inMat.cols, inMat.rows,
                     static_cast<int>(inMat.step),
                     QImage::Format_Indexed8);

        image.setColorTable(sColorTable);
#endif
        return image;
    }

    default:
        //			qWarning() << "CVS::cvMatToQImage() - cv::Mat image type not handled in switch:" << inMat.type();
        break;
    }

    return QImage();
}

static QColor colorFromInfo(const std::string &colorStr)
{
    if(colorStr == "green"){
        return QColor(0, 255, 0);
    }
    if(colorStr == "blue"){
        return QColor(0, 120, 255);
    }
    if(colorStr == "cyan"){
        return QColor(0, 220, 220);
    }
    return QColor(255, 0, 0);
}

static QString displayResultName(int result)
{
    if(HAS_MASK(result, WrapMat::RESULT::NG)){
        return "NG";
    }
    if(HAS_MASK(result, WrapMat::RESULT::RECHECK)){
        return "RECHECK";
    }
    if(HAS_MASK(result, WrapMat::RESULT::OK)){
        return "OK";
    }
    return "UNCHECK";
}

static QRect normalizedRect(const cv::Rect &rect, const QSize &imageSize)
{
    QRect qrect(rect.x, rect.y, rect.width, rect.height);
    return qrect.intersected(QRect(QPoint(0, 0), imageSize));
}

static void drawTextWithBack(QPainter &painter, const QPoint &point, const QString &text, const QColor &color)
{
    QFontMetrics fm(painter.font());
    QRect textRect = fm.boundingRect(text).adjusted(-4, -2, 4, 2);
    textRect.moveTopLeft(point);
    painter.fillRect(textRect, QColor(0, 0, 0, 160));
    painter.setPen(color);
    painter.drawText(textRect.adjusted(4, 1, -4, -1), Qt::AlignLeft | Qt::AlignVCenter, text);
}

static QImage buildAnnotatedResultImage(const WrapMat &mat)
{
    QImage image = MatToQImage(mat.Image).copy();
    if(image.isNull()){
        return image;
    }

    QPainter painter(&image);
    painter.setRenderHint(QPainter::Antialiasing, true);
    QFont font = painter.font();
    font.setPointSize(qMax(12, image.width() / 90));
    font.setBold(true);
    painter.setFont(font);

    QColor titleColor = colorFromInfo(mat.ColorStr);
    painter.setPen(QPen(QColor(0, 220, 220), 2));
    painter.drawRect(QRect(QPoint((int)mat.ROI_C1, (int)mat.ROI_R1),
                           QPoint((int)mat.ROI_C2, (int)mat.ROI_R2)));

    QString title = "Result:" + displayResultName(mat.Result) +
                    " Cost:" + QString::number(mat.costTime) + "ms";
    if(!mat.ResultStr.isEmpty()){
        title += " " + mat.ResultStr;
    }
    drawTextWithBack(painter, QPoint(10, 10), title, titleColor);

    const auto &drawInfos = mat.Infos.empty() ? mat.TotalInfos : mat.Infos;
    for(const auto &info : drawInfos){
        QColor color = colorFromInfo(info.ColorStr);
        QRect rect = normalizedRect(info.rect, image.size());
        if(rect.isEmpty()){
            continue;
        }

        painter.setPen(QPen(color, 2));
        painter.drawRect(rect);

        int textX = qMax(2, rect.left());
        int textY = qMax(36, rect.top() + 4);
        QString classText = QString::fromStdString(info.Classes) +
                            ":" + QString::number(info.confidence, 'f', 2);
        drawTextWithBack(painter, QPoint(textX, textY), classText, color);
        drawTextWithBack(painter, QPoint(textX, textY + 22),
                         "V:" + QString::number((int)info.Brightness), color);
        drawTextWithBack(painter, QPoint(textX, textY + 44),
                         "C:" + QString::number((int)info.CCT), color);
    }

    painter.end();
    return image;
}

static QString buildAnnotationToolTip(const WrapMat &mat)
{
    QStringList lines;
    lines << "Result: " + displayResultName(mat.Result);
    if(!mat.ResultStr.isEmpty()){
        lines << "Info: " + mat.ResultStr;
    }
    lines << "Camera: " + QString::number(mat.CameraIndex + 1);
    lines << "Point: " + QString::number(mat.SnapIndex + 1);
    lines << "Trigger: " + QString::number(mat.timeStampEvt);
    lines << "Snap: " + QString::number(mat.timeStampSnap);

    const auto &infos = mat.Infos.empty() ? mat.TotalInfos : mat.Infos;
    for(size_t i = 0; i < infos.size(); ++i){
        const auto &info = infos.at(i);
        lines << QString("#%1 %2 conf:%3 V:%4 C:%5")
                     .arg(i + 1)
                     .arg(QString::fromStdString(info.Classes))
                     .arg(QString::number(info.confidence, 'f', 2))
                     .arg((int)info.Brightness)
                     .arg((int)info.CCT);
    }
    return lines.join("\n");
}



void FormDxfFile::resizeEvent(QResizeEvent *event){
    QWidget::resizeEvent(event);
    //ctrlPannel->resize(LabelWidth, this->height()/2);
    //showResult->resize(LabelWidth, this->height()/2);
    // ctrlPannel->setFixedHeight(this->height()/2);
    // showResult->setFixedHeight(this->height()/2);
    // canvasViews.at(0)->setFixedHeight(this->height()/2);
    // canvasViews.at(1)->setFixedHeight(this->height()/2);
}


void FormDxfFile::DispImage(const WrapMat & Image, int mapIdx, bool isShowResult)
{
    //用于显示缓存中的结果
    if(!isValidMapIdx(mapIdx) && Image.Image.empty()){
        return;
    }

#ifdef USE_LABEL_DISP
    QImage displayImage = isShowResult ? buildAnnotatedResultImage(Image) : MatToQImage(Image.Image).copy();
    showResult->setPixmap(QPixmap::fromImage(displayImage.scaled(showResult->size(),Qt::KeepAspectRatio,Qt::SmoothTransformation)));
    showResult->setToolTip(buildAnnotationToolTip(Image));
    showResult->setScaledContents(true);
    showResult->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);
#else
    HalconCpp::HObject hObj;
    try{
        auto Handle = showResult->GetHandle();
        HALKit::MatToHObj(Image.Image,hObj);
        HalconCpp::DispObj(hObj,Handle);
        double R1 = GetPrjD(KEY_RECT1_R1(mapIdx));
        double C1 = GetPrjD(KEY_RECT1_R2(mapIdx));
        double R2 = GetPrjD(KEY_RECT1_C1(mapIdx));
        double C2 = GetPrjD(KEY_RECT1_C2(mapIdx));
        if(isShowResult){
            HalconCpp::SetColor(Handle, "cyan");
            HalconCpp::GenRectangle1(&hObj,R1,C1,R2,C2);
            HalconCpp::DispObj(hObj,Handle);
        }
    }
    catch(std::exception & e){
        (void)e;
    }
#endif
}

void FormDxfFile::updatePath(int mapIdx)
{
    try{
        auto dotSize = canvasViews.at(mapIdx)->UnsortedItem.size();
        if(dotSize < 1){return;}
        ShowCAD(mapIdx);
        int DXFStartFrom = GetPrjI(KEY_STARTFROM(mapIdx));
        SortItemRunPath(mapIdx,(ALIGN_CORNER)DXFStartFrom);
        ShowPath(mapIdx);
        FitView(mapIdx);
        auto  outer = getOuter(mapIdx);

        double offsetx = 0;
        double offsety = 0;
        //然后根据角点进行偏移
        //这里特别注意的是，图像y方向是相反的
        switch(GetPrjI(KEY_ALIGN_CORNER(mapIdx))){
        case 0:
            offsetx =  outer.topLeft().x();
            offsety =  -outer.topLeft().y();
            break;
        case 1:
            offsetx =  outer.topRight().x();
            offsety =  -outer.topRight().y();
            break;
        case 2:
            offsetx =  outer.bottomLeft().x();
            offsety =  -outer.bottomLeft().y();
            break;
        case 3:
            offsetx =  outer.bottomRight().x();
            offsety =  -outer.bottomRight().y();
            break;
        default:
            break;
        }

        //为更新映射色温而进行
        float compensateX = GetSettingD(KEY_ALIGN_AXIS_X(mapIdx));
        float compensateY = GetSettingD(KEY_ALIGN_AXIS_Y(mapIdx));
        for(auto & p : canvasViews.at(mapIdx)->SortedItem)    {
            //算法重新计算就可以了
            float _x = (float)p->data(USERINFO_POINTX).toDouble() + compensateX;
            float _y = (float)p->data(USERINFO_POINTY).toDouble() + compensateY;
            auto x = _x - offsetx;
            auto y = _y - offsety;
            p->setData(USERINFO_MAPIDX,QString::number(mapIdx));
            p->setData(USERINFO_POINTXOFFSET,QString::number(x));
            p->setData(USERINFO_POINTYOFFSET,QString::number(y));

        }
        updateMapTable(mapIdx, true);

    }catch(std::exception & e){
        (void)e;
    }
    emit updatePathData(canvasViews.at(mapIdx)->SortedItem, mapIdx);
}

void FormDxfFile::updateMapTable(int mapIdx, bool NeedLoadFromJson, bool UpdateLayerColor){
    std::vector<LayerInfo> Infos;
    std::unordered_map<QString, int> NoRepeatLayer;

    //从序列化里读取，当然整体的只看图层即可，如果反序列化里没有图层信息，默认0

    try{
        for(auto & p : canvasViews.at(mapIdx)->SortedItem)    {
            auto LayerName = p->data(USERINFO_LAYER_NAME).toString();
            NoRepeatLayer[LayerName] = 1;
        }
        for(auto p : NoRepeatLayer){
            LayerInfo linfo;
            linfo.LayerName = p.first;
            Infos.push_back(linfo);
        }

        if(NeedLoadFromJson){

           // FormHistory::Ins()->addInfo(tr("deserialization"));
            // 反序列化示例
            // 打印或使用反序列化的数据
            auto StrLayerInfo = GetSettingS(KEY_MAPINFO(mapIdx));
            std::vector<LayerInfo> deserializedInfos;
            QStringList items = StrLayerInfo.split("; ", Qt::SkipEmptyParts);
            for (const auto& item : items) {
                QStringList parts = item.split(", ");
                if (parts.size() == 3) {
                    LayerInfo info;
                    info.LayerName = parts[0].split(": ")[1];
                    info.CCT = parts[1].split(": ")[1].toInt();
                    info.Sigma = parts[2].split(": ")[1].toInt();
                    deserializedInfos.push_back(info);
                }
            }

            for (const auto& info : deserializedInfos) {
                qDebug() << "Deserialized LayerInfo - Layer:" << info.LayerName << ", CCT:" << info.CCT << ", Sigma:" << info.Sigma;
            }
            //进行反序列化，然后就知道要更新的的东西了
            // 更新 Infos 中的 CCT 和 Sigma 值
            for (auto& info : Infos) {
                for (const auto& deserializedInfo : deserializedInfos) {
                    if (info.LayerName == deserializedInfo.LayerName) {
                        info.CCT = deserializedInfo.CCT;
                        info.Sigma = deserializedInfo.Sigma;
                        break;
                    }
                }
            }
            

            //根据CCT进行染色
            if(UpdateLayerColor){
                int r = 255, g = 255, b = 0;
                //两层for循环来决定颜色
                for(auto & p : canvasViews.at(mapIdx)->SortedItem)    {
                    //清洗数据，防止上一次的保留导致错误
                    p->setData(USERINFO_CCT,QString::number((int)0));
                    p->setData(USERINFO_CCT_OFFSET,QString::number((int)0));
                    auto LayerName = p->data(USERINFO_LAYER_NAME).toString();
                    for(auto & info : Infos){
                        if(LayerName == info.LayerName){
                            auto cctValue = info.CCT;
                            if((cctValue > 1000) & (cctValue < 50000)){
                                CvAlgrothim::CCTToRGB(cctValue, &r, &g, &b);
                                p->setData(USERINFO_CCT,QString::number(info.CCT));
                                p->setData(USERINFO_CCT_OFFSET,QString::number(info.Sigma));
                            }
                            else{
                                //不进行检测
                                r = 255;
                                g = 255;
                                b = 0;
                            }
                            QBrush brush(QColor(r,g,b));
                            p->setBrush(brush);
                        }
                    }
                }

            }

        }
        

        ctrlPannel->formCCT->UpdateTable(Infos, mapIdx);
    }catch(std::out_of_range & e){
        (void)e;
    }
}

void FormDxfFile::setItemResult(int Idx, int Result, int mapIdx, QString ErrorInfo)
{
    //搞不好有bug，因为是异步传输,其他线程
    CHECK_MAPIDX(mapIdx);
    try{
        // Check if this item is in a skipped column - keep pink if so
        if(Result == (int)WrapMat::RESULT::UNCHECK){
            QStringList columnMap = GetSettingS(KEY_LEAK_COLUMN_MAP(mapIdx)).split(",", Qt::SkipEmptyParts);
            QStringList skipColumns = GetSettingS(KEY_LEAK_SKIP_COLUMNS(mapIdx)).split(",", Qt::SkipEmptyParts);
            if(Idx < columnMap.size() && !skipColumns.isEmpty()){
                int itemColumn = columnMap.at(Idx).toInt();
                int itemColumnOneBased = itemColumn + 1;
                for(const QString &sc : skipColumns){
                    bool ok = false;
                    int skipCol = sc.trimmed().toInt(&ok);
                    if(!ok) continue;
                    if(skipCol == itemColumn || skipCol == itemColumnOneBased){
                        auto item = canvasViews.at(mapIdx)->SortedItem.at(Idx);
                        item->setVisible(true);
                        item->setBrush(QBrush(QColor(255, 0, 255))); // keep pink
                        item->setData(USERINFO_ERRORINFO, "Skipped");
                        return;
                    }
                }
            }
        }

        QColor color;
        WrapMat::RESULT result = (WrapMat::RESULT)Result;
        switch(result){
        case WrapMat::RESULT::UNCHECK:
            color = QColor(255,255,0);
            break;
        case WrapMat::RESULT::OK:
            color = QColor(0,255,0);
            break;
        case WrapMat::RESULT::NG:
            color = QColor(255,0,0);
            break;
        case WrapMat::RESULT::RECHECK:
            color = QColor(0,0,255);
            break;
        default:
            color = QColor(255,0,255);
            break;
        }
        auto item = canvasViews.at(mapIdx)->SortedItem.at(Idx);
        item->setVisible(true);
        item->setBrush(QBrush(color));
        item->setData(USERINFO_ERRORINFO, ErrorInfo);
    }catch(std::exception & e)
    {
        (void)e;
    }
}

void FormDxfFile::setLabelResult(QString Content, QString ColorStr, int mapIdx)
{
    //搞不好有bug，因为是异步传输,其他线程
    CHECK_MAPIDX(mapIdx);
    Result[mapIdx]->setStyleSheet(ColorStr);
    Result[mapIdx]->setText(Content);
}


QRectF FormDxfFile::getOuter(int mapIdx)
{
    CHECK_MAPIDX(mapIdx);
    return canvasViews.at(mapIdx)->getFitView();
}


void FormDxfFile::clearItemResult(int mapIdx)
{
    CHECK_MAPIDX(mapIdx);
    try{
        // Load column map and skip columns
        QStringList columnMap = GetSettingS(KEY_LEAK_COLUMN_MAP(mapIdx)).split(",", Qt::SkipEmptyParts);
        QStringList skipColumns = GetSettingS(KEY_LEAK_SKIP_COLUMNS(mapIdx)).split(",", Qt::SkipEmptyParts);

        auto & sortedItems = canvasViews.at(mapIdx)->SortedItem;
        for(int i = 0; i < (int)sortedItems.size(); ++i){
            auto qitem = reinterpret_cast<QAbstractGraphicsShapeItem*>(sortedItems.at(i));

            // Check if this item is in a skipped column
            bool isSkipped = false;
            if(i < columnMap.size() && !skipColumns.isEmpty()){
                int itemColumn = columnMap.at(i).toInt();
                int itemColumnOneBased = itemColumn + 1;
                for(const QString &sc : skipColumns){
                    bool ok = false;
                    int skipCol = sc.trimmed().toInt(&ok);
                    if(!ok) continue;
                    if(skipCol == itemColumn || skipCol == itemColumnOneBased){
                        isSkipped = true;
                        break;
                    }
                }
            }

            if(isSkipped){
                qitem->setBrush(QBrush(QColor(255, 0, 255))); // pink for skipped
            }else{
                qitem->setBrush(QBrush(QColor(255, 255, 0))); // yellow for normal
            }
        }

    }catch(std::exception & e)
    {
        (void)e;
    }
}


void FormDxfFile::addItem(QGraphicsItem *item, int mapIdx)
{
    try{
        deviceSences.at(mapIdx)->addItem(item);
    }catch(std::exception & e)
    {
        (void)e;
    }
}

bool FormDxfFile::readFile(QString fileName, int mapIdx, bool isSavePath, ALIGN_CORNER A_c, SORT_METHOD sort ){
    try{
        bool isOK = canvasViews.at(mapIdx)->loadFile(fileName.toLocal8Bit().data());
        if(false == isOK){
            return false;
        }
        if(isSavePath){
            SetSettingS(KEY_DXF_PATH(mapIdx), fileName);
            MSerials::SaveSettingData();
        }
        return isOK;
    }catch(std::exception & e)
    {
        (void)e;
    }
    return false;
}

void FormDxfFile::ShowCAD(int mapIdx){
    CHECK_MAPIDX(mapIdx);
    canvasViews.at(mapIdx)->showCadElement();
}

void FormDxfFile::ShowPath(int mapIdx){
    CHECK_MAPIDX(mapIdx);
    canvasViews.at(mapIdx)->showAlgrothimPath();
}


std::tuple<int,int> FormDxfFile::SortItemRunPath(int mapIdx , ALIGN_CORNER A_c , SORT_METHOD sort )
{
    CHECK_MAPIDX(mapIdx);
    auto & unsorted_items = canvasViews.at(mapIdx)->UnsortedItem;
    auto & sorted_items = canvasViews.at(mapIdx)->SortedItem;
    int Cols = 0, Rows = 0;
    if(unsorted_items.empty()){
        return std::make_tuple(Rows,Cols);
    }
    bool isXLeft = false, isYTop = false;
    const double Accuracy = 1.0;
    std::vector<_DotMap> TempLineDots;
    std::vector<std::vector<_DotMap>> TempDots;
    try{
        switch (A_c)
        {
        case ALIGN_CORNER::TOP_LEFT:
            isXLeft = true;
            isYTop = true;
            break;
        case ALIGN_CORNER::TOP_RIGHT:
            isXLeft = false;
            isYTop = true;
            break;
        case ALIGN_CORNER::BOTTOM_LEFT:
            isXLeft = true;
            isYTop = false;
            break;
        case ALIGN_CORNER::BOTTOM_RIGHT:
            isXLeft = false;
            isYTop = false;
            break;
        default:
            return std::make_tuple(Rows,Cols);
        }
        // 辅助标记为0
        std::vector<_DotMap> TestDots;
        for(auto & d: unsorted_items){
            auto x = d->data(USERINFO_POINTX).toDouble();
            auto y = d->data(USERINFO_POINTY).toDouble();
            auto index = d->data(USERINFO_INDEX).toInt();
            auto uid = d->data(USERINFO_UID).toInt();
            TestDots.push_back(_DotMap(d,x,y,index,uid));
        }
        auto DotSize = TestDots.size();
        // 沿着X平行运行
        if (1)
        {
            if(isXLeft){
                std::sort(TestDots.begin(), TestDots.end(), [](_DotMap a, _DotMap b)
                          { return (a.x < b.x); });
            }else{
                std::sort(TestDots.begin(), TestDots.end(), [](_DotMap a, _DotMap b)
                          { return (a.x > b.x); });
            }
            double CurLineX = TestDots[0].x;
            for (size_t i = 0; i < TestDots.size(); i++)
            {
                bool isNewLine =  (abs(CurLineX - TestDots[i].x) > Accuracy)?true:false;
                if (isNewLine){
                    if(!TempLineDots.empty()){
                        TempDots.push_back(TempLineDots);
                        TempLineDots.clear();
                    }
                }
                TempLineDots.push_back(TestDots[i]);
                CurLineX = TestDots[i].x;
            }
            if (!TempLineDots.empty()){
                TempDots.push_back(TempLineDots);
                TempLineDots.clear();
            }
            int reidx=0;
            sorted_items.clear();
            for (auto &line : TempDots){
                Cols++;
                if (isYTop){
                    std::sort(line.begin(), line.end(), [](_DotMap a, _DotMap b)
                              { return (a.y > b.y); });
                }
                else{
                    std::sort(line.begin(), line.end(), [](_DotMap a, _DotMap b)
                              { return (a.y < b.y); });
                }
                for (auto &d : line){
                    d.item->setData(USERINFO_REDIRECTIDX,QString::number(reidx++));
                    sorted_items.push_back(d.item);
                }
                isYTop = !isYTop;
            }
            Rows =(int)(DotSize / Cols);
        }
    }catch(std::exception & e)
    {
        (void)e;
    }

    for(auto & item : sorted_items){
        item->setData(USERINFO_COLS,QString::number(Cols));
        item->setData(USERINFO_ROWS,QString::number(Rows));
    }

    return std::make_tuple(Rows,Cols);
}

void FormDxfFile::FitView(int mapIdx)
{
    CHECK_MAPIDX(mapIdx);
    canvasViews.at(mapIdx)->fitInViewEx(canvasViews.at(mapIdx)->getFitView());
}


FormDxfFile::~FormDxfFile()
{
    for(auto & c : canvasViews){
        delete c;
    }

    for(auto & d: deviceSences){
        delete d;
    }

    for(auto & s: stackedWidgets){
        delete s;
    }

    delete layout;
    delete ui;
}
