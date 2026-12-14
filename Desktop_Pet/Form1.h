#pragma once

/**
 * @file Form1.h
 * @brief Managed C++/CLI presentation tier for transparent pet rendering, Mega aura overlay, and HUD simulator.
 */

#include <cmath>
#include "CompanionPet.h"
#include "SystemMonitor.h"
#include "NetworkMonitor.h"
#include "PetBrain.h"

 /**
  * @namespace CppCLRWinFormsProject
  * @brief Managed C++/CLI Windows Forms presentation layer.
  */
namespace CppCLRWinFormsProject {

	using namespace System;
	using namespace System::ComponentModel;
	using namespace System::Collections;
	using namespace System::Windows::Forms;
	using namespace System::Data;
	using namespace System::Drawing;
	using namespace DesktopPetCore;

	// 專用的全螢幕滑鼠穿透特效視窗（繼承 Form 以直接存取 protected DoubleBuffered 與 CreateParams）
	public ref class AuraOverlayForm : public System::Windows::Forms::Form
	{
	public:
		AuraOverlayForm(void)
		{
			this->DoubleBuffered = true;
			this->SetStyle(
				System::Windows::Forms::ControlStyles::AllPaintingInWmPaint |
				System::Windows::Forms::ControlStyles::UserPaint |
				System::Windows::Forms::ControlStyles::OptimizedDoubleBuffer,
				true
			);
		}

	protected:
		virtual property System::Windows::Forms::CreateParams^ CreateParams {
			System::Windows::Forms::CreateParams^ get() override {
				System::Windows::Forms::CreateParams^ cp = System::Windows::Forms::Form::CreateParams;
				// WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOOLWINDOW（完全滑鼠穿透且不佔工作列）
				cp->ExStyle |= 0x00080000 | 0x00000020 | 0x00000080;
				return cp;
			}
		}

		virtual property bool ShowWithoutActivation {
			bool get() override { return true; }
		}
	};

	public ref struct StageSprites {
		System::Drawing::Bitmap^ idle;
		System::Drawing::Bitmap^ petted;
		System::Drawing::Bitmap^ eating;
		System::Drawing::Bitmap^ sleep;
		System::Drawing::Bitmap^ morning;
		System::Drawing::Bitmap^ evening;
		System::Drawing::Bitmap^ charging;
		System::Drawing::Bitmap^ batLow;
		System::Drawing::Bitmap^ batCritical;
		System::Drawing::Bitmap^ lag;
		array<System::Drawing::Bitmap^>^ dragged;
		array<System::Drawing::Bitmap^>^ walk;
		array<System::Drawing::Bitmap^>^ fly;
		array<System::Drawing::Bitmap^>^ overheat;
		array<System::Drawing::Bitmap^>^ overload;
		array<System::Drawing::Bitmap^>^ typingSlow;
		array<System::Drawing::Bitmap^>^ typingFast;
		array<System::Drawing::Bitmap^>^ typingFever;
	};

	public ref struct MegaSprites {
		array<System::Drawing::Bitmap^>^ idle;
		array<System::Drawing::Bitmap^>^ fly;
		System::Drawing::Bitmap^ burst;
	};

	public value struct EmberParticle {
		float x;
		float y;
		float vx;
		float vy;
		float size;
		float life;
		float maxLife;
	};

	// Mega 飛行火焰拖尾節點
	public value struct TrailPoint {
		float x;
		float y;
		float life;
	};

	public ref class Form1 : public System::Windows::Forms::Form
	{
	public:
		Form1(void)
		{
			EnableDpiAwareness();
			InitializeComponent();

			this->FormBorderStyle = System::Windows::Forms::FormBorderStyle::None;
			this->TopMost = true;
			this->ShowInTaskbar = false;
			this->DoubleBuffered = true;
			this->AllowDrop = true;
			this->BackColor = System::Drawing::Color::Magenta;
			this->TransparencyKey = System::Drawing::Color::Magenta;

			pet = new CompanionPet();
			monitor = new SystemMonitor();
			netMonitor = new NetworkMonitor();
			netMonitor->start();
			brain = new PetBrain();

			canvasSize = 200;
			spriteDrawSize = 176;
			this->ClientSize = System::Drawing::Size(canvasSize, canvasSize);

			System::Drawing::Rectangle workArea = System::Windows::Forms::Screen::PrimaryScreen->WorkingArea;
			pet->setGroundY(static_cast<float>(workArea.Bottom));

			posX = static_cast<float>(workArea.Right - 300);
			posY = static_cast<float>(workArea.Bottom - canvasSize);
			prevPosX = posX;
			velX = 0.0f;
			velY = 0.0f;
			facingRight = true;

			this->Location = System::Drawing::Point(static_cast<int>(posX), static_cast<int>(posY));

			stageSprites = gcnew array<StageSprites^>(3);
			stageSprites[0] = LoadStageSprites(L"charmander", false);
			stageSprites[1] = LoadStageSprites(L"charmeleon", false);
			stageSprites[2] = LoadStageSprites(L"dragon", true);

			megaDrawSize = 192;
			megaXSprites = LoadMegaSprites(L"megax", stageSprites[2]->idle);
			megaYSprites = LoadMegaSprites(L"megay", stageSprites[2]->idle);

			embers = gcnew array<EmberParticle>(64);
			flameTrail = gcnew array<TrailPoint>(20);
			rng = gcnew System::Random();

			InitHudAndSimulator(workArea.Bottom);
			InitLevelWindow(workArea);
			InitScreenAuraOverlay(workArea);

			this->MouseDown += gcnew System::Windows::Forms::MouseEventHandler(this, &Form1::OnPetMouseDown);
			this->MouseMove += gcnew System::Windows::Forms::MouseEventHandler(this, &Form1::OnPetMouseMove);
			this->MouseUp += gcnew System::Windows::Forms::MouseEventHandler(this, &Form1::OnPetMouseUp);
			this->DragEnter += gcnew System::Windows::Forms::DragEventHandler(this, &Form1::OnPetDragEnter);
			this->DragDrop += gcnew System::Windows::Forms::DragEventHandler(this, &Form1::OnPetDragDrop);

			moveTimer = gcnew System::Windows::Forms::Timer();
			moveTimer->Interval = 33;
			moveTimer->Tick += gcnew System::EventHandler(this, &Form1::OnMoveTimerTick);
			moveTimer->Start();
		}

	protected:
		~Form1()
		{
			if (moveTimer != nullptr) moveTimer->Stop();
			if (hudForm != nullptr) hudForm->Close();
			if (levelForm != nullptr) levelForm->Close();
			if (auraForm != nullptr) auraForm->Close();
			if (netMonitor != nullptr) { netMonitor->stop(); delete netMonitor; netMonitor = nullptr; }
			if (pet != nullptr) { delete pet; pet = nullptr; }
			if (monitor != nullptr) { delete monitor; monitor = nullptr; }
			if (brain != nullptr) { delete brain; brain = nullptr; }
			if (components) { delete components; }
		}

	private:
		CompanionPet* pet;
		SystemMonitor* monitor;
		NetworkMonitor* netMonitor;
		PetBrain* brain;
		System::Windows::Forms::Timer^ moveTimer;
		System::ComponentModel::Container^ components;

		System::Windows::Forms::Form^ hudForm;
		System::Windows::Forms::Label^ hudLabel;
		System::Windows::Forms::CheckBox^ chkMockMode;
		System::Windows::Forms::TrackBar^ tbCpu;
		System::Windows::Forms::TrackBar^ tbRam;
		System::Windows::Forms::TrackBar^ tbKpm;
		System::Windows::Forms::TrackBar^ tbBat;
		System::Windows::Forms::CheckBox^ chkMockAC;
		System::Windows::Forms::TrackBar^ tbTime;
		System::Windows::Forms::TrackBar^ tbWinT;
		System::Windows::Forms::CheckBox^ chkMockWinValid;
		System::Windows::Forms::TrackBar^ tbPing;
		System::Windows::Forms::CheckBox^ chkMockOffline;
		System::Windows::Forms::Panel^ expMarkerPanel;
		System::Windows::Forms::TrackBar^ tbExp;

		System::Windows::Forms::Form^ levelForm;
		System::Windows::Forms::Panel^ levelPanel;
		bool isLevelExpanded = false;
		bool isPerchedOnLevelBtn = false;
		int levelAnchorRight = 0;
		int levelAnchorTop = 0;
		int lastDisplayedExp = -1;
		int lastDisplayedStage = -1;
		int lastDisplayedMega = -1;
		int lastDisplayedMegaSec = -1;
		System::Drawing::Rectangle btnMegaXRect;
		System::Drawing::Rectangle btnMegaYRect;

		AuraOverlayForm^ auraForm;
		array<EmberParticle>^ embers;
		array<TrailPoint>^ flameTrail;
		int trailHead = 0;
		float trailSpawnTimer = 0.0f;
		bool prevMegaBursting = false;
		float burstWaveTimer = 0.0f;
		float burstOriginX = 0.0f;
		float burstOriginY = 0.0f;
		System::Random^ rng;
		float auraPulsePhase = 0.0f;

		int canvasSize = 200;
		int spriteDrawSize = 176;
		int megaDrawSize = 192;
		array<StageSprites^>^ stageSprites;
		MegaSprites^ megaXSprites;
		MegaSprites^ megaYSprites;

		float frameTimer = 0.0f;
		int frameIndex = 0;
		int megaStepIndex = 0;
		float walkCyclePhase = 0.0f;
		float snorePhase = 0.0f;
		float sparkPhase = 0.0f;
		float strugglePhase = 0.0f;
		float lagStutterTimer = 0.0f;
		int currentPingMs = -2;

		float posX = 0.0f, posY = 0.0f, prevPosX = 0.0f;
		float velX = 0.0f, velY = 0.0f;
		bool facingRight = true;
		bool isMoving = false;
		bool isFalling = false;
		bool isFlyingToWindow = false;
		bool isPerching = false;
		bool isReturningHome = false;
		bool isChargingNow = false;

		float megaYTargetX = 400.0f;
		float megaYTargetY = 180.0f;
		float megaYRetargetTimer = 0.0f;

		System::Drawing::Point dragOffset;
		System::Drawing::Point dragStartScreen;
		System::Drawing::Point lastDragScreen;
		float throwVx = 0.0f, throwVy = 0.0f;

		int lastWinLeft = 0, lastWinRight = 0, lastWinTop = 0;
		bool hasLastWin = false;

		array<System::Drawing::Bitmap^>^ LoadFramePair(String^ f0, String^ f1, System::Drawing::Bitmap^ fallback)
		{
			array<System::Drawing::Bitmap^>^ arr = gcnew array<System::Drawing::Bitmap^>(2);
			arr[0] = LoadSprite(f0, spriteDrawSize);
			arr[1] = LoadSprite(f1, spriteDrawSize);
			if (arr[0] == nullptr) arr[0] = fallback;
			if (arr[1] == nullptr) arr[1] = arr[0];
			return arr;
		}

		MegaSprites^ LoadMegaSprites(String^ prefix, System::Drawing::Bitmap^ fallback)
		{
			MegaSprites^ m = gcnew MegaSprites();
			System::Drawing::Bitmap^ i0 = LoadSprite(prefix + L"_idle_0.png", megaDrawSize);
			System::Drawing::Bitmap^ i1 = LoadSprite(prefix + L"_idle_1.png", megaDrawSize);
			if (i0 == nullptr) i0 = LoadSprite(prefix + L"_idle.png", megaDrawSize);
			if (i0 == nullptr) i0 = fallback;
			if (i1 == nullptr) i1 = i0;

			m->idle = gcnew array<System::Drawing::Bitmap^>(2);
			m->idle[0] = i0;
			m->idle[1] = i1;

			System::Drawing::Bitmap^ f0 = LoadSprite(prefix + L"_fly_0.png", megaDrawSize);
			System::Drawing::Bitmap^ f1 = LoadSprite(prefix + L"_fly_1.png", megaDrawSize);
			System::Drawing::Bitmap^ f2 = LoadSprite(prefix + L"_fly_2.png", megaDrawSize);
			if (f0 == nullptr) f0 = i0;
			if (f1 == nullptr) f1 = f0;
			if (f2 == nullptr) f2 = f1;

			m->fly = gcnew array<System::Drawing::Bitmap^>(4);
			m->fly[0] = f0;
			m->fly[1] = f1;
			m->fly[2] = f2;
			m->fly[3] = f1;

			m->burst = LoadSprite(prefix + L"_burst.png", megaDrawSize);
			if (m->burst == nullptr) m->burst = f2;
			return m;
		}

		StageSprites^ LoadStageSprites(String^ prefix, bool hasWings)
		{
			StageSprites^ s = gcnew StageSprites();
			s->idle = LoadSprite(prefix + L"_idle.png", spriteDrawSize);
			System::Drawing::Bitmap^ w0 = LoadSprite(prefix + L"_walk_0.png", spriteDrawSize);
			System::Drawing::Bitmap^ w1 = LoadSprite(prefix + L"_walk_1.png", spriteDrawSize);

			s->petted = LoadSprite(prefix + L"_pet.png", spriteDrawSize);
			s->eating = LoadSprite(prefix + L"_eat.png", spriteDrawSize);
			s->sleep = LoadSprite(prefix + L"_sleep.png", spriteDrawSize);
			s->morning = LoadSprite(prefix + L"_morning.png", spriteDrawSize);
			s->evening = LoadSprite(prefix + L"_evening.png", spriteDrawSize);
			s->charging = LoadSprite(prefix + L"_charging.png", spriteDrawSize);
			s->batLow = LoadSprite(prefix + L"_bat_low.png", spriteDrawSize);
			s->batCritical = LoadSprite(prefix + L"_lowbat.png", spriteDrawSize);
			if (s->batLow == nullptr) s->batLow = s->batCritical;
			if (s->batCritical == nullptr) s->batCritical = s->batLow;
			s->lag = LoadSprite(prefix + L"_lag.png", spriteDrawSize);

			if (s->idle == nullptr && w0 != nullptr) s->idle = w0;
			if (s->idle == nullptr && w1 != nullptr) s->idle = w1;
			if (s->idle == nullptr && s->petted != nullptr) s->idle = s->petted;
			if (s->idle == nullptr && s->eating != nullptr) s->idle = s->eating;
			if (s->idle == nullptr && s->sleep != nullptr) s->idle = s->sleep;

			if (w0 == nullptr) w0 = s->idle;
			if (w1 == nullptr) w1 = w0;

			s->dragged = LoadFramePair(prefix + L"_dragged.png", prefix + L"_dragged_1.png", s->idle);
			if (s->idle == nullptr && s->dragged[0] != nullptr) {
				s->idle = s->dragged[0];
				if (w0 == nullptr) w0 = s->idle;
				if (w1 == nullptr) w1 = s->idle;
			}

			s->walk = gcnew array<System::Drawing::Bitmap^>(4);
			s->walk[0] = w0;
			s->walk[1] = (s->idle != nullptr) ? s->idle : w0;
			s->walk[2] = w1;
			s->walk[3] = (s->idle != nullptr) ? s->idle : w1;

			if (hasWings) {
				s->fly = LoadFramePair(prefix + L"_fly_0.png", prefix + L"_fly_1.png", s->dragged[0]);
			}
			else {
				s->fly = s->dragged;
			}

			System::Drawing::Bitmap^ ohFallback = LoadSprite(prefix + L"_overheat.png", spriteDrawSize);
			if (ohFallback == nullptr) ohFallback = s->idle;
			s->overheat = LoadFramePair(prefix + L"_overheat_0.png", prefix + L"_overheat_1.png", ohFallback);

			System::Drawing::Bitmap^ olFallback = LoadSprite(prefix + L"_overload.png", spriteDrawSize);
			if (olFallback == nullptr) olFallback = s->idle;
			s->overload = LoadFramePair(prefix + L"_overload_0.png", prefix + L"_overload_1.png", olFallback);

			System::Drawing::Bitmap^ baseTyp0 = LoadSprite(prefix + L"_typing_0.png", spriteDrawSize);
			System::Drawing::Bitmap^ baseTyp1 = LoadSprite(prefix + L"_typing_1.png", spriteDrawSize);
			if (prefix == L"charmeleon" && baseTyp0 != nullptr) {
				baseTyp0->RotateFlip(System::Drawing::RotateFlipType::RotateNoneFlipX);
			}
			if (baseTyp0 == nullptr) baseTyp0 = s->idle;
			if (baseTyp1 == nullptr) baseTyp1 = baseTyp0;

			s->typingSlow = LoadFramePair(prefix + L"_typing_slow_0.png", prefix + L"_typing_slow_1.png", baseTyp0);
			s->typingFast = LoadFramePair(prefix + L"_typing_fast_0.png", prefix + L"_typing_fast_1.png", baseTyp0);
			s->typingFever = LoadFramePair(prefix + L"_typing_fever_0.png", prefix + L"_typing_fever_1.png", baseTyp0);
			if (s->typingSlow[1] == s->typingSlow[0]) s->typingSlow[1] = baseTyp1;
			if (s->typingFast[1] == s->typingFast[0]) s->typingFast[1] = baseTyp1;
			if (s->typingFever[1] == s->typingFever[0]) s->typingFever[1] = baseTyp1;

			return s;
		}

		System::Drawing::Bitmap^ LoadSprite(String^ fileName, int targetSz)
		{
			try {
				if (String::IsNullOrEmpty(fileName)) return nullptr;
				String^ fullPath = System::IO::Path::Combine(System::Windows::Forms::Application::StartupPath, fileName);
				if (!System::IO::File::Exists(fullPath)) {
					if (System::IO::File::Exists(fileName)) fullPath = fileName;
					else return nullptr;
				}

				System::Drawing::Bitmap^ raw = gcnew System::Drawing::Bitmap(fullPath);
				if (raw == nullptr || raw->Width <= 0 || raw->Height <= 0) {
					if (raw != nullptr) delete raw;
					return nullptr;
				}

				System::Drawing::Bitmap^ clean = gcnew System::Drawing::Bitmap(
					raw->Width, raw->Height, System::Drawing::Imaging::PixelFormat::Format32bppArgb
				);
				{
					Graphics^ g = Graphics::FromImage(clean);
					g->DrawImage(raw, 0, 0, raw->Width, raw->Height);
					delete g;
				}
				delete raw;

				System::Drawing::Rectangle srcRect(0, 0, clean->Width, clean->Height);
				System::Drawing::Imaging::BitmapData^ srcData = clean->LockBits(
					srcRect, System::Drawing::Imaging::ImageLockMode::ReadWrite, System::Drawing::Imaging::PixelFormat::Format32bppArgb
				);
				int srcBytes = System::Math::Abs(srcData->Stride) * clean->Height;
				array<System::Byte>^ srcPx = gcnew array<System::Byte>(srcBytes);
				System::Runtime::InteropServices::Marshal::Copy(srcData->Scan0, srcPx, 0, srcBytes);

				for (int i = 0; i < srcBytes; i += 4) {
					int b = srcPx[i], g = srcPx[i + 1], r = srcPx[i + 2], a = srcPx[i + 3];
					if (a == 0 || (r > 135 && b > 135 && g < 150 && (r - g) > 35 && (b - g) > 35)) {
						srcPx[i] = 0; srcPx[i + 1] = 0; srcPx[i + 2] = 0; srcPx[i + 3] = 0;
					}
				}
				System::Runtime::InteropServices::Marshal::Copy(srcPx, 0, srcData->Scan0, srcBytes);
				clean->UnlockBits(srcData);

				System::Drawing::Bitmap^ scaled = gcnew System::Drawing::Bitmap(
					targetSz, targetSz, System::Drawing::Imaging::PixelFormat::Format32bppArgb
				);
				{
					Graphics^ g = Graphics::FromImage(scaled);
					g->Clear(System::Drawing::Color::Transparent);
					g->InterpolationMode = System::Drawing::Drawing2D::InterpolationMode::HighQualityBicubic;
					g->SmoothingMode = System::Drawing::Drawing2D::SmoothingMode::HighQuality;
					g->PixelOffsetMode = System::Drawing::Drawing2D::PixelOffsetMode::HighQuality;
					g->DrawImage(clean, 0, 0, targetSz, targetSz);
					delete g;
				}
				delete clean;

				System::Drawing::Rectangle dstRect(0, 0, targetSz, targetSz);
				System::Drawing::Imaging::BitmapData^ dstData = scaled->LockBits(
					dstRect, System::Drawing::Imaging::ImageLockMode::ReadWrite, System::Drawing::Imaging::PixelFormat::Format32bppArgb
				);
				int dstBytes = System::Math::Abs(dstData->Stride) * targetSz;
				array<System::Byte>^ dstPx = gcnew array<System::Byte>(dstBytes);
				System::Runtime::InteropServices::Marshal::Copy(dstData->Scan0, dstPx, 0, dstBytes);

				for (int i = 0; i < dstBytes; i += 4) {
					if (dstPx[i + 3] < 110) {
						dstPx[i] = 0; dstPx[i + 1] = 0; dstPx[i + 2] = 0; dstPx[i + 3] = 0;
					}
					else {
						dstPx[i + 3] = 255;
					}
				}
				System::Runtime::InteropServices::Marshal::Copy(dstPx, 0, dstData->Scan0, dstBytes);
				scaled->UnlockBits(dstData);
				return scaled;
			}
			catch (System::Exception^) {
				return nullptr;
			}
		}

		void InitScreenAuraOverlay(System::Drawing::Rectangle workArea)
		{
			auraForm = gcnew AuraOverlayForm();
			auraForm->FormBorderStyle = System::Windows::Forms::FormBorderStyle::None;
			auraForm->TopMost = true;
			auraForm->ShowInTaskbar = false;
			auraForm->StartPosition = System::Windows::Forms::FormStartPosition::Manual;
			auraForm->Bounds = workArea;
			auraForm->BackColor = System::Drawing::Color::Black;
			auraForm->TransparencyKey = System::Drawing::Color::Black;
			auraForm->Paint += gcnew System::Windows::Forms::PaintEventHandler(this, &Form1::OnAuraFormPaint);
			auraForm->Visible = false;
		}

		void ResetEmbers(System::Drawing::Rectangle workArea, bool isMegaX)
		{
			if (embers == nullptr || rng == nullptr) return;
			for (int i = 0; i < embers->Length; ++i) {
				embers[i].x = static_cast<float>(rng->Next(workArea.Left, workArea.Right));
				embers[i].y = static_cast<float>(rng->Next(workArea.Top, workArea.Bottom));
				embers[i].vx = static_cast<float>(rng->Next(-36, 37));
				embers[i].vy = isMegaX
					? static_cast<float>(-rng->Next(85, 200))
					: static_cast<float>(rng->Next(35, 105));
				embers[i].size = static_cast<float>(rng->Next(4, 11));
				embers[i].maxLife = static_cast<float>(rng->Next(14, 34)) * 0.1f;
				embers[i].life = static_cast<float>(rng->Next(0, 20)) * 0.1f;
			}
			if (flameTrail != nullptr) {
				for (int i = 0; i < flameTrail->Length; ++i) {
					flameTrail[i].life = 0.0f;
				}
			}
		}

		// 繪製折線狀蒼藍閃電電弧（Mega X 專屬炫炮特效）
		void DrawLightningBolt(Graphics^ g, System::Drawing::Pen^ outerPen, System::Drawing::Pen^ corePen, float x1, float y1, float x2, float y2, int segments)
		{
			if (segments < 2) return;
			array<System::Drawing::PointF>^ pts = gcnew array<System::Drawing::PointF>(segments + 1);
			pts[0] = System::Drawing::PointF(x1, y1);
			pts[segments] = System::Drawing::PointF(x2, y2);
			for (int i = 1; i < segments; ++i) {
				float t = static_cast<float>(i) / static_cast<float>(segments);
				float px = x1 + (x2 - x1) * t + static_cast<float>(rng->Next(-22, 23));
				float py = y1 + (y2 - y1) * t + static_cast<float>(rng->Next(-22, 23));
				pts[i] = System::Drawing::PointF(px, py);
			}
			g->DrawLines(outerPen, pts);
			g->DrawLines(corePen, pts);
		}

		void UpdateAuraAndEmbers(float dt, System::Drawing::Rectangle workArea)
		{
			if (auraForm == nullptr || brain == nullptr) return;
			MegaForm mf = brain->getMegaForm();
			if (mf == MegaForm::NONE) {
				if (auraForm->Visible) auraForm->Visible = false;
				prevMegaBursting = false;
				burstWaveTimer = 0.0f;
				return;
			}

			if (!auraForm->Visible) {
				auraForm->Bounds = workArea;
				auraForm->Show();
				ResetEmbers(workArea, mf == MegaForm::MEGA_X);
			}

			auraPulsePhase += dt * 5.0f;
			bool isMegaX = (mf == MegaForm::MEGA_X);

			// 偵測點擊爆焰／剛變身瞬間 -> 引爆全螢幕衝擊波
			bool burstingNow = brain->isMegaBursting();
			if (burstingNow && !prevMegaBursting) {
				burstWaveTimer = 0.85f;
				burstOriginX = posX + canvasSize * 0.5f - workArea.Left;
				burstOriginY = posY + canvasSize * 0.5f - workArea.Top;
			}
			prevMegaBursting = burstingNow;
			if (burstWaveTimer > 0.0f) burstWaveTimer -= dt;

			// 記錄 Mega 飛行焰尾路徑
			trailSpawnTimer += dt;
			if (trailSpawnTimer >= 0.04f && flameTrail != nullptr) {
				trailSpawnTimer = 0.0f;
				flameTrail[trailHead].x = posX + canvasSize * 0.5f - workArea.Left + (facingRight ? -24.0f : 24.0f);
				flameTrail[trailHead].y = posY + canvasSize * 0.55f - workArea.Top;
				flameTrail[trailHead].life = 0.65f;
				trailHead = (trailHead + 1) % flameTrail->Length;
			}
			if (flameTrail != nullptr) {
				for (int i = 0; i < flameTrail->Length; ++i) {
					if (flameTrail[i].life > 0.0f) {
						flameTrail[i].life -= dt;
						flameTrail[i].y += isMegaX ? (-18.0f * dt) : (8.0f * dt);
					}
				}
			}

			// 更新全螢幕火星／日照光塵
			for (int i = 0; i < embers->Length; ++i) {
				embers[i].x += embers[i].vx * dt;
				embers[i].y += embers[i].vy * dt;
				embers[i].life += dt;

				if (embers[i].life >= embers[i].maxLife ||
					embers[i].y < workArea.Top - 12 ||
					embers[i].y > workArea.Bottom + 12) {
					embers[i].life = 0.0f;
					embers[i].x = static_cast<float>(rng->Next(workArea.Left, workArea.Right));
					embers[i].y = isMegaX
						? static_cast<float>(workArea.Bottom - rng->Next(0, 45))
						: static_cast<float>(workArea.Top + rng->Next(0, 45));
				}
			}

			auraForm->Invalidate();
		}

		// 升級版全螢幕領域展開特效（雙層光框＋飛行焰尾＋四角電弧／旋轉日輪＋全螢幕爆焰衝擊波＋高對比銘牌）
		System::Void OnAuraFormPaint(System::Object^ sender, System::Windows::Forms::PaintEventArgs^ e)
		{
			if (brain == nullptr || auraForm == nullptr) return;
			MegaForm mf = brain->getMegaForm();
			if (mf == MegaForm::NONE) return;

			Graphics^ g = e->Graphics;
			g->SmoothingMode = System::Drawing::Drawing2D::SmoothingMode::AntiAlias;
			g->TextRenderingHint = System::Drawing::Text::TextRenderingHint::ClearTypeGridFit;

			int w = auraForm->ClientSize.Width;
			int h = auraForm->ClientSize.Height;
			float pulse = 0.5f + 0.5f * std::sin(auraPulsePhase);
			bool isMegaX = (mf == MegaForm::MEGA_X);

			// 1. 飛行火焰殘影拖尾（Flame Trail）
			if (flameTrail != nullptr) {
				System::Drawing::SolidBrush^ trailOuter = gcnew System::Drawing::SolidBrush(
					isMegaX ? System::Drawing::Color::FromArgb(20, 130, 255) : System::Drawing::Color::FromArgb(255, 115, 15)
				);
				System::Drawing::SolidBrush^ trailMid = gcnew System::Drawing::SolidBrush(
					isMegaX ? System::Drawing::Color::FromArgb(100, 235, 255) : System::Drawing::Color::FromArgb(255, 215, 65)
				);
				System::Drawing::SolidBrush^ trailCore = gcnew System::Drawing::SolidBrush(System::Drawing::Color::FromArgb(245, 252, 255));

				for (int i = 0; i < flameTrail->Length; ++i) {
					if (flameTrail[i].life > 0.0f) {
						float k = flameTrail[i].life / 0.65f;
						float rad = 6.0f + k * 20.0f;
						float cx = flameTrail[i].x;
						float cy = flameTrail[i].y;
						g->FillEllipse(trailOuter, cx - rad, cy - rad, rad * 2.0f, rad * 2.0f);
						g->FillEllipse(trailMid, cx - rad * 0.62f, cy - rad * 0.62f, rad * 1.24f, rad * 1.24f);
						if (k > 0.45f) {
							g->FillEllipse(trailCore, cx - rad * 0.28f, cy - rad * 0.28f, rad * 0.56f, rad * 0.56f);
						}
					}
				}
				delete trailOuter;
				delete trailMid;
				delete trailCore;
			}

			// 2. 點擊爆焰／變身瞬間：全螢幕三層衝擊波＋12道放射爆焰光束
			if (burstWaveTimer > 0.0f) {
				float p = 1.0f - (burstWaveTimer / 0.85f); // 0 -> 1
				float maxR = 320.0f;
				float r1 = 35.0f + p * maxR;
				float r2 = 15.0f + p * (maxR * 0.72f);

				System::Drawing::Pen^ waveOuter = gcnew System::Drawing::Pen(
					isMegaX ? System::Drawing::Color::FromArgb(20, 145, 255) : System::Drawing::Color::FromArgb(255, 130, 15),
					6.0f * (1.0f - p) + 1.5f
				);
				System::Drawing::Pen^ waveInner = gcnew System::Drawing::Pen(
					isMegaX ? System::Drawing::Color::FromArgb(180, 250, 255) : System::Drawing::Color::FromArgb(255, 245, 170),
					3.0f * (1.0f - p) + 1.0f
				);

				g->DrawEllipse(waveOuter, burstOriginX - r1, burstOriginY - r1, r1 * 2.0f, r1 * 2.0f);
				g->DrawEllipse(waveInner, burstOriginX - r2, burstOriginY - r2, r2 * 2.0f, r2 * 2.0f);

				// 12 道放射狀爆焰光束
				for (int b = 0; b < 12; ++b) {
					float ang = b * 0.5236f + p * 0.35f;
					float innerLen = r2 * 0.75f;
					float outerLen = r1 * 1.18f;
					g->DrawLine(waveOuter,
						burstOriginX + std::cos(ang) * innerLen, burstOriginY + std::sin(ang) * innerLen,
						burstOriginX + std::cos(ang) * outerLen, burstOriginY + std::sin(ang) * outerLen);
					g->DrawLine(waveInner,
						burstOriginX + std::cos(ang) * (innerLen + 8.0f), burstOriginY + std::sin(ang) * (innerLen + 8.0f),
						burstOriginX + std::cos(ang) * (outerLen - 6.0f), burstOriginY + std::sin(ang) * (outerLen - 6.0f));
				}

				delete waveOuter;
				delete waveInner;
			}

			if (isMegaX) {
				// 3A. Mega X：雙層電光藍龍焰邊框 + 四角龍紋 + 隨機竄出電弧閃電
				int borderThick = 8 + static_cast<int>(pulse * 6.0f);
				System::Drawing::Pen^ outerPen = gcnew System::Drawing::Pen(System::Drawing::Color::FromArgb(16, 115, 255), static_cast<float>(borderThick));
				System::Drawing::Pen^ innerPen = gcnew System::Drawing::Pen(System::Drawing::Color::FromArgb(135, 245, 255), 2.5f);
				g->DrawRectangle(outerPen, borderThick / 2, borderThick / 2, w - borderThick, h - borderThick);
				g->DrawRectangle(innerPen, borderThick + 2, borderThick + 2, w - (borderThick + 2) * 2, h - (borderThick + 2) * 2);

				// 四角蒼藍電弧閃電
				System::Drawing::Pen^ boltOuter = gcnew System::Drawing::Pen(System::Drawing::Color::FromArgb(30, 165, 255), 4.0f);
				System::Drawing::Pen^ boltCore = gcnew System::Drawing::Pen(System::Drawing::Color::FromArgb(220, 252, 255), 1.6f);
				int arcLen = 135 + static_cast<int>(pulse * 55.0f);
				if (rng->Next(0, 10) < 7) DrawLightningBolt(g, boltOuter, boltCore, 6.0f, 6.0f, static_cast<float>(arcLen), static_cast<float>(arcLen * 0.65f), 5);
				if (rng->Next(0, 10) < 7) DrawLightningBolt(g, boltOuter, boltCore, static_cast<float>(w - 6), 6.0f, static_cast<float>(w - arcLen), static_cast<float>(arcLen * 0.65f), 5);
				if (rng->Next(0, 10) < 7) DrawLightningBolt(g, boltOuter, boltCore, 6.0f, static_cast<float>(h - 6), static_cast<float>(arcLen), static_cast<float>(h - arcLen * 0.65f), 5);
				if (rng->Next(0, 10) < 7) DrawLightningBolt(g, boltOuter, boltCore, static_cast<float>(w - 6), static_cast<float>(h - 6), static_cast<float>(w - arcLen), static_cast<float>(h - arcLen * 0.65f), 5);
				delete boltOuter;
				delete boltCore;
				delete outerPen;
				delete innerPen;

				// 蒼藍上升火星
				System::Drawing::SolidBrush^ sparkOuter = gcnew System::Drawing::SolidBrush(System::Drawing::Color::FromArgb(25, 155, 255));
				System::Drawing::SolidBrush^ sparkCore = gcnew System::Drawing::SolidBrush(System::Drawing::Color::FromArgb(215, 252, 255));
				for (int i = 0; i < embers->Length; ++i) {
					float sz = embers[i].size;
					g->FillEllipse(sparkOuter, embers[i].x, embers[i].y, sz, sz);
					g->FillEllipse(sparkCore, embers[i].x + sz * 0.25f, embers[i].y + sz * 0.25f, sz * 0.5f, sz * 0.5f);
				}
				delete sparkOuter;
				delete sparkCore;

				// 頂部高對比深海藍發光銘牌橫幅
				System::Drawing::Font^ bannerFont = gcnew System::Drawing::Font(L"Consolas", 10.5f, FontStyle::Bold);
				String^ banner = String::Format(L"◆ MEGA CHARIZARD X : BLUE FLARE DOMAIN (EXP x3) [{0:F0}s] ◆", brain->getMegaRemaining());
				System::Drawing::SizeF bSz = g->MeasureString(banner, bannerFont);
				int bx = static_cast<int>((w - bSz.Width) * 0.5f) - 16;
				int bw = static_cast<int>(bSz.Width) + 32;
				System::Drawing::Rectangle plate(bx, 12, bw, 30);
				System::Drawing::SolidBrush^ plateBg = gcnew System::Drawing::SolidBrush(System::Drawing::Color::FromArgb(14, 24, 48));
				System::Drawing::Pen^ plateBorder = gcnew System::Drawing::Pen(System::Drawing::Color::FromArgb(65, 210, 255), 2.0f);
				g->FillRectangle(plateBg, plate);
				g->DrawRectangle(plateBorder, plate);
				g->DrawString(banner, bannerFont, Brushes::Cyan, static_cast<float>(bx + 16), 18.0f);
				delete plateBg;
				delete plateBorder;
				delete bannerFont;
			}
			else {
				// 3B. Mega Y：雙層烈日金邊框 + 頂部旋轉太陽日輪＋交錯長短光芒
				int borderThick = 7 + static_cast<int>(pulse * 5.0f);
				System::Drawing::Pen^ outerPen = gcnew System::Drawing::Pen(System::Drawing::Color::FromArgb(255, 120, 15), static_cast<float>(borderThick));
				System::Drawing::Pen^ innerPen = gcnew System::Drawing::Pen(System::Drawing::Color::FromArgb(255, 230, 95), 2.5f);
				g->DrawRectangle(outerPen, borderThick / 2, borderThick / 2, w - borderThick, h - borderThick);
				g->DrawRectangle(innerPen, borderThick + 2, borderThick + 2, w - (borderThick + 2) * 2, h - (borderThick + 2) * 2);
				delete outerPen;
				delete innerPen;

				// 頂端旋轉雙層太陽日輪與射線
				int sunCx = w / 2;
				int sunCy = 10;
				System::Drawing::SolidBrush^ sunOuter = gcnew System::Drawing::SolidBrush(System::Drawing::Color::FromArgb(255, 145, 20));
				System::Drawing::SolidBrush^ sunInner = gcnew System::Drawing::SolidBrush(System::Drawing::Color::FromArgb(255, 238, 125));
				System::Drawing::Pen^ rayMain = gcnew System::Drawing::Pen(System::Drawing::Color::FromArgb(255, 175, 35), 3.0f);
				System::Drawing::Pen^ raySub = gcnew System::Drawing::Pen(System::Drawing::Color::FromArgb(255, 235, 125), 1.8f);

				for (int r = -6; r <= 6; ++r) {
					float ang = 1.5708f + r * 0.21f + std::sin(auraPulsePhase * 0.45f) * 0.05f;
					bool longRay = (r % 2 == 0);
					float len = longRay ? (135.0f + pulse * 45.0f) : (85.0f + (1.0f - pulse) * 30.0f);
					g->DrawLine(longRay ? rayMain : raySub,
						static_cast<float>(sunCx), static_cast<float>(sunCy + 10),
						sunCx + std::cos(ang) * len, sunCy + std::sin(ang) * len);
				}
				g->FillEllipse(sunOuter, sunCx - 50, sunCy - 28, 100, 62);
				g->FillEllipse(sunInner, sunCx - 34, sunCy - 20, 68, 44);
				delete sunOuter;
				delete sunInner;
				delete rayMain;
				delete raySub;

				// 金色日照光塵
				System::Drawing::SolidBrush^ dustOuter = gcnew System::Drawing::SolidBrush(System::Drawing::Color::FromArgb(255, 155, 25));
				System::Drawing::SolidBrush^ dustCore = gcnew System::Drawing::SolidBrush(System::Drawing::Color::FromArgb(255, 250, 195));
				for (int i = 0; i < embers->Length; ++i) {
					float sz = embers[i].size;
					g->FillEllipse(dustOuter, embers[i].x, embers[i].y, sz, sz);
					g->FillEllipse(dustCore, embers[i].x + sz * 0.25f, embers[i].y + sz * 0.25f, sz * 0.5f, sz * 0.5f);
				}
				delete dustOuter;
				delete dustCore;

				// 頂部高對比暗金發光銘牌橫幅
				System::Drawing::Font^ bannerFont = gcnew System::Drawing::Font(L"Consolas", 10.5f, FontStyle::Bold);
				String^ banner = String::Format(L"☀ MEGA CHARIZARD Y : DROUGHT SUNLIGHT DOMAIN (IMMUNE) [{0:F0}s] ☀", brain->getMegaRemaining());
				System::Drawing::SizeF bSz = g->MeasureString(banner, bannerFont);
				int bx = static_cast<int>((w - bSz.Width) * 0.5f) - 16;
				int bw = static_cast<int>(bSz.Width) + 32;
				System::Drawing::Rectangle plate(bx, 48, bw, 30);
				System::Drawing::SolidBrush^ plateBg = gcnew System::Drawing::SolidBrush(System::Drawing::Color::FromArgb(48, 26, 10));
				System::Drawing::Pen^ plateBorder = gcnew System::Drawing::Pen(System::Drawing::Color::Gold, 2.0f);
				g->FillRectangle(plateBg, plate);
				g->DrawRectangle(plateBorder, plate);
				g->DrawString(banner, bannerFont, Brushes::Gold, static_cast<float>(bx + 16), 54.0f);
				delete plateBg;
				delete plateBorder;
				delete bannerFont;
			}
		}

		System::Windows::Forms::TrackBar^ AddSliderRow(String^ title, int y, int minVal, int maxVal, int initVal)
		{
			Label^ lbl = gcnew Label();
			lbl->Text = title;
			lbl->ForeColor = System::Drawing::Color::White;
			lbl->Font = gcnew System::Drawing::Font(L"Consolas", 9.0f);
			lbl->Location = System::Drawing::Point(12, y + 4);
			lbl->Size = System::Drawing::Size(68, 22);
			hudForm->Controls->Add(lbl);

			TrackBar^ tb = gcnew TrackBar();
			tb->Minimum = minVal;
			tb->Maximum = maxVal;
			tb->Value = initVal;
			tb->TickStyle = TickStyle::None;
			tb->AutoSize = false;
			tb->Location = System::Drawing::Point(84, y);
			tb->Size = System::Drawing::Size(270, 26);
			tb->Anchor = AnchorStyles::Top | AnchorStyles::Left | AnchorStyles::Right;
			hudForm->Controls->Add(tb);
			return tb;
		}

		System::Void OnWinTSliderScroll(System::Object^ sender, System::EventArgs^ e)
		{
			if (chkMockMode != nullptr) chkMockMode->Checked = true;
			if (chkMockWinValid != nullptr) chkMockWinValid->Checked = true;
			isPerchedOnLevelBtn = false;
		}

		System::Void OnExpSliderScroll(System::Object^ sender, System::EventArgs^ e)
		{
			if (brain != nullptr && tbExp != nullptr) {
				brain->setExp(static_cast<float>(tbExp->Value));
			}
		}

		System::Void OnExpMarkerPaint(System::Object^ sender, System::Windows::Forms::PaintEventArgs^ e)
		{
			if (expMarkerPanel == nullptr) return;
			Graphics^ g = e->Graphics;
			g->SmoothingMode = System::Drawing::Drawing2D::SmoothingMode::AntiAlias;

			int pw = expMarkerPanel->ClientSize.Width;
			int trackLeft = 12;
			int trackW = pw - 24;
			if (trackW <= 20) return;

			int x1 = trackLeft + static_cast<int>(trackW * (PetBrain::EXP_TO_CHARMELEON / PetBrain::EXP_MAX));
			int x2 = trackLeft + static_cast<int>(trackW * (PetBrain::EXP_TO_CHARIZARD / PetBrain::EXP_MAX));

			System::Drawing::Font^ f = gcnew System::Drawing::Font(L"Microsoft JhengHei", 7.5f, FontStyle::Bold);

			float txt1X = static_cast<float>(x1 - 28);
			if (txt1X < 0.0f) txt1X = 0.0f;
			g->DrawString(L"500 火恐龍", f, Brushes::Orange, txt1X, 0.0f);
			g->FillEllipse(Brushes::Orange, x1 - 4, 15, 8, 8);

			float txt2X = static_cast<float>(x2 - 34);
			if (txt2X > static_cast<float>(pw - 76)) txt2X = static_cast<float>(pw - 76);
			g->DrawString(L"1500 噴火龍", f, Brushes::Gold, txt2X, 0.0f);
			g->FillEllipse(Brushes::Gold, x2 - 4, 15, 8, 8);

			delete f;
		}

		System::Void OnHudResize(System::Object^ sender, System::EventArgs^ e)
		{
			if (expMarkerPanel != nullptr) expMarkerPanel->Invalidate();
		}

		void InitLevelWindow(System::Drawing::Rectangle workArea)
		{
			levelAnchorRight = workArea.Right - 36;
			levelAnchorTop = workArea.Bottom - canvasSize - 110;
			if (levelAnchorTop < workArea.Top + 210) levelAnchorTop = workArea.Top + 210;

			levelForm = gcnew System::Windows::Forms::Form();
			levelForm->FormBorderStyle = System::Windows::Forms::FormBorderStyle::None;
			levelForm->TopMost = true;
			levelForm->ShowInTaskbar = false;
			levelForm->StartPosition = System::Windows::Forms::FormStartPosition::Manual;
			levelForm->BackColor = System::Drawing::Color::FromArgb(26, 26, 28);

			levelPanel = gcnew Panel();
			levelPanel->Dock = DockStyle::Fill;
			levelPanel->BackColor = System::Drawing::Color::FromArgb(26, 26, 28);
			levelPanel->Cursor = Cursors::Hand;
			levelPanel->Paint += gcnew System::Windows::Forms::PaintEventHandler(this, &Form1::OnLevelPanelPaint);
			levelPanel->MouseClick += gcnew System::Windows::Forms::MouseEventHandler(this, &Form1::OnLevelPanelMouseClick);
			levelForm->Controls->Add(levelPanel);

			isLevelExpanded = false;
			ApplyLevelWindowLayout();
			levelForm->Show();
		}

		void ApplyLevelWindowLayout()
		{
			if (levelForm == nullptr) return;
			int w = isLevelExpanded ? 416 : 168;
			int h = isLevelExpanded ? 176 : 38;
			levelForm->ClientSize = System::Drawing::Size(w, h);
			levelForm->Location = System::Drawing::Point(levelAnchorRight - w, levelAnchorTop);
			if (levelPanel != nullptr) levelPanel->Invalidate();
		}

		System::Void OnLevelPanelMouseClick(System::Object^ sender, System::Windows::Forms::MouseEventArgs^ e)
		{
			if (isLevelExpanded && brain != nullptr) {
				if (btnMegaXRect.Contains(e->Location)) {
					if (brain->activateMega(MegaForm::MEGA_X)) {
						isPerchedOnLevelBtn = false;
						if (tbExp != nullptr) tbExp->Value = static_cast<int>(brain->getExp());
						levelPanel->Invalidate();
					}
					return;
				}
				if (btnMegaYRect.Contains(e->Location)) {
					if (brain->activateMega(MegaForm::MEGA_Y)) {
						isPerchedOnLevelBtn = false;
						if (tbExp != nullptr) tbExp->Value = static_cast<int>(brain->getExp());
						levelPanel->Invalidate();
					}
					return;
				}
			}

			isLevelExpanded = !isLevelExpanded;
			ApplyLevelWindowLayout();
		}

		System::Void OnLevelPanelPaint(System::Object^ sender, System::Windows::Forms::PaintEventArgs^ e)
		{
			if (brain == nullptr || levelPanel == nullptr) return;
			Graphics^ g = e->Graphics;
			g->SmoothingMode = System::Drawing::Drawing2D::SmoothingMode::AntiAlias;
			g->TextRenderingHint = System::Drawing::Text::TextRenderingHint::ClearTypeGridFit;

			int pw = levelPanel->ClientSize.Width;
			int ph = levelPanel->ClientSize.Height;
			float curExp = brain->getExp();
			EvolutionStage st = brain->getStage();
			MegaForm mf = brain->getMegaForm();

			String^ shortLabel = L"★ Lv.1 小火龍 ▼";
			String^ stageTitle = L"Lv.1 小火龍";
			String^ nextGoalText = String::Format(L"EXP {0:F0} / 500 ▲", curExp);
			System::Drawing::Color accentColor = System::Drawing::Color::FromArgb(255, 145, 55);

			if (mf == MegaForm::MEGA_X) {
				shortLabel = String::Format(L"◆ MEGA X ({0:F0}s) ▼", brain->getMegaRemaining());
				stageTitle = L"超級噴火龍 X (EXP x3)";
				nextGoalText = String::Format(L"剩餘 {0:F0}s ▲", brain->getMegaRemaining());
				accentColor = System::Drawing::Color::DeepSkyBlue;
			}
			else if (mf == MegaForm::MEGA_Y) {
				shortLabel = String::Format(L"☀ MEGA Y ({0:F0}s) ▼", brain->getMegaRemaining());
				stageTitle = L"超級噴火龍 Y (日照免疫)";
				nextGoalText = String::Format(L"剩餘 {0:F0}s ▲", brain->getMegaRemaining());
				accentColor = System::Drawing::Color::Gold;
			}
			else if (st == EvolutionStage::CHARMELEON) {
				shortLabel = L"★ Lv.2 火恐龍 ▼";
				stageTitle = L"Lv.2 火恐龍";
				nextGoalText = String::Format(L"EXP {0:F0} / 1500 ▲", curExp);
				accentColor = System::Drawing::Color::FromArgb(255, 85, 65);
			}
			else if (st == EvolutionStage::CHARIZARD) {
				shortLabel = L"★ Lv.3 噴火龍 ▼";
				stageTitle = L"Lv.3 噴火龍 MAX";
				nextGoalText = String::Format(L"EXP {0:F0} / 2000 ▲", curExp);
				accentColor = System::Drawing::Color::Gold;
			}

			System::Drawing::Pen^ borderPen = gcnew System::Drawing::Pen(accentColor, 2.0f);
			g->DrawRectangle(borderPen, 1, 1, pw - 2, ph - 2);
			delete borderPen;

			System::Drawing::SolidBrush^ accentBrush = gcnew System::Drawing::SolidBrush(accentColor);

			if (!isLevelExpanded) {
				System::Drawing::Font^ btnFont = gcnew System::Drawing::Font(L"Microsoft JhengHei", 8.8f, FontStyle::Bold);
				System::Drawing::StringFormat^ sf = gcnew System::Drawing::StringFormat();
				sf->Alignment = System::Drawing::StringAlignment::Center;
				sf->LineAlignment = System::Drawing::StringAlignment::Center;
				g->DrawString(shortLabel, btnFont, accentBrush, System::Drawing::RectangleF(0.0f, 0.0f, static_cast<float>(pw), static_cast<float>(ph)), sf);
				delete sf;
				delete btnFont;
				delete accentBrush;
				return;
			}

			System::Drawing::Font^ titleFont = gcnew System::Drawing::Font(L"Microsoft JhengHei", 9.5f, FontStyle::Bold);
			System::Drawing::Font^ expFont = gcnew System::Drawing::Font(L"Consolas", 8.8f, FontStyle::Bold);
			System::Drawing::Font^ nodeFont = gcnew System::Drawing::Font(L"Microsoft JhengHei", 7.8f, FontStyle::Bold);

			g->DrawString(stageTitle, titleFont, accentBrush, 14.0f, 12.0f);
			System::Drawing::SizeF expSize = g->MeasureString(nextGoalText, expFont);
			g->DrawString(nextGoalText, expFont, Brushes::WhiteSmoke, static_cast<float>(pw) - expSize.Width - 12.0f, 14.0f);

			int lineLeft = 34;
			int lineRight = pw - 34;
			int lineW = lineRight - lineLeft;
			int lineY = 56;

			System::Drawing::Pen^ bgPen = gcnew System::Drawing::Pen(System::Drawing::Color::FromArgb(72, 72, 72), 6.0f);
			bgPen->StartCap = System::Drawing::Drawing2D::LineCap::Round;
			bgPen->EndCap = System::Drawing::Drawing2D::LineCap::Round;
			g->DrawLine(bgPen, lineLeft, lineY, lineRight, lineY);

			float ratio = curExp / PetBrain::EXP_MAX;
			if (ratio < 0.0f) ratio = 0.0f;
			if (ratio > 1.0f) ratio = 1.0f;
			int curX = lineLeft + static_cast<int>(lineW * ratio);

			if (curX > lineLeft) {
				System::Drawing::Pen^ fillPen = gcnew System::Drawing::Pen(accentColor, 6.0f);
				fillPen->StartCap = System::Drawing::Drawing2D::LineCap::Round;
				fillPen->EndCap = System::Drawing::Drawing2D::LineCap::Round;
				g->DrawLine(fillPen, lineLeft, lineY, curX, lineY);
				delete fillPen;
			}

			array<float>^ milestones = gcnew array<float>{ 0.0f, PetBrain::EXP_TO_CHARMELEON, PetBrain::EXP_TO_CHARIZARD };
			array<String^>^ labels = gcnew array<String^>{ L"0\n小火龍", L"500\n火恐龍", L"1500\n噴火龍" };

			for (int i = 0; i < 3; ++i) {
				int mx = lineLeft + static_cast<int>(lineW * (milestones[i] / PetBrain::EXP_MAX));
				bool reached = (curExp >= milestones[i]);

				System::Drawing::Brush^ dotBrush = reached ? accentBrush : Brushes::DimGray;
				g->FillEllipse(dotBrush, mx - 5, lineY - 5, 10, 10);
				g->DrawEllipse(Pens::White, mx - 5, lineY - 5, 10, 10);

				System::Drawing::StringFormat^ sf = gcnew System::Drawing::StringFormat();
				sf->Alignment = System::Drawing::StringAlignment::Center;
				g->DrawString(
					labels[i],
					nodeFont,
					reached ? Brushes::White : Brushes::Gray,
					System::Drawing::RectangleF(static_cast<float>(mx - 34), static_cast<float>(lineY + 11), 68.0f, 38.0f),
					sf
				);
				delete sf;
			}

			g->FillEllipse(Brushes::White, curX - 4, lineY - 4, 8, 8);

			int btnY = 122;
			int btnH = 38;
			int btnW = (pw - 42) / 2;
			btnMegaXRect = System::Drawing::Rectangle(14, btnY, btnW, btnH);
			btnMegaYRect = System::Drawing::Rectangle(14 + btnW + 14, btnY, btnW, btnH);

			System::Drawing::StringFormat^ btnSf = gcnew System::Drawing::StringFormat();
			btnSf->Alignment = System::Drawing::StringAlignment::Center;
			btnSf->LineAlignment = System::Drawing::StringAlignment::Center;

			if (mf != MegaForm::NONE) {
				System::Drawing::Rectangle barBg(14, btnY, pw - 28, btnH);
				g->FillRectangle(Brushes::Black, barBg);
				float remRatio = brain->getMegaRemaining() / PetBrain::MEGA_DURATION;
				if (remRatio < 0.0f) remRatio = 0.0f;
				int fillW = static_cast<int>((pw - 32) * remRatio);
				System::Drawing::SolidBrush^ barFill = gcnew System::Drawing::SolidBrush(
					(mf == MegaForm::MEGA_X) ? System::Drawing::Color::FromArgb(25, 130, 220) : System::Drawing::Color::FromArgb(220, 150, 20)
				);
				g->FillRectangle(barFill, 16, btnY + 2, fillW, btnH - 4);
				g->DrawRectangle((mf == MegaForm::MEGA_X) ? Pens::DeepSkyBlue : Pens::Gold, barBg);

				String^ activeTxt = (mf == MegaForm::MEGA_X)
					? String::Format(L"◆ MEGA X 蒼藍領域 ({0:F1}s) — 點擊爆焰!", brain->getMegaRemaining())
					: String::Format(L"☀ MEGA Y 日照領域 ({0:F1}s) — 點擊爆焰!", brain->getMegaRemaining());
				g->DrawString(activeTxt, nodeFont, Brushes::White, System::Drawing::RectangleF(14.0f, static_cast<float>(btnY), static_cast<float>(pw - 28), static_cast<float>(btnH)), btnSf);
				delete barFill;
			}
			else {
				bool unlocked = brain->canMegaEvolve();

				System::Drawing::SolidBrush^ xBg = gcnew System::Drawing::SolidBrush(
					unlocked ? System::Drawing::Color::FromArgb(18, 58, 96) : System::Drawing::Color::FromArgb(40, 40, 44)
				);
				System::Drawing::Pen^ xPen = gcnew System::Drawing::Pen(
					unlocked ? System::Drawing::Color::DeepSkyBlue : System::Drawing::Color::DimGray, 1.8f
				);
				g->FillRectangle(xBg, btnMegaXRect);
				g->DrawRectangle(xPen, btnMegaXRect);
				g->DrawString(
					unlocked ? L"◆ Mega X (-100)\n伴飛 + EXP x3" : L"[鎖定] Mega X\n需 1600 EXP",
					nodeFont,
					unlocked ? Brushes::LightSkyBlue : Brushes::Gray,
					System::Drawing::RectangleF(static_cast<float>(btnMegaXRect.X), static_cast<float>(btnMegaXRect.Y), static_cast<float>(btnMegaXRect.Width), static_cast<float>(btnMegaXRect.Height)),
					btnSf
				);
				delete xBg;
				delete xPen;

				System::Drawing::SolidBrush^ yBg = gcnew System::Drawing::SolidBrush(
					unlocked ? System::Drawing::Color::FromArgb(92, 62, 16) : System::Drawing::Color::FromArgb(40, 40, 44)
				);
				System::Drawing::Pen^ yPen = gcnew System::Drawing::Pen(
					unlocked ? System::Drawing::Color::Gold : System::Drawing::Color::DimGray, 1.8f
				);
				g->FillRectangle(yBg, btnMegaYRect);
				g->DrawRectangle(yPen, btnMegaYRect);
				g->DrawString(
					unlocked ? L"☀ Mega Y (-100)\n全螢幕巡航 + 免疫" : L"[鎖定] Mega Y\n需 1600 EXP",
					nodeFont,
					unlocked ? Brushes::Gold : Brushes::Gray,
					System::Drawing::RectangleF(static_cast<float>(btnMegaYRect.X), static_cast<float>(btnMegaYRect.Y), static_cast<float>(btnMegaYRect.Width), static_cast<float>(btnMegaYRect.Height)),
					btnSf
				);
				delete yBg;
				delete yPen;
			}

			delete btnSf;
			delete bgPen;
			delete accentBrush;
			delete titleFont;
			delete expFont;
			delete nodeFont;
		}

		void InitHudAndSimulator(int maxScreenY)
		{
			hudForm = gcnew System::Windows::Forms::Form();
			hudForm->FormBorderStyle = System::Windows::Forms::FormBorderStyle::Sizable;
			hudForm->MaximizeBox = false;
			hudForm->Text = L"SysMonitor HUD + 進化模擬器 (可自由縮放)";
			hudForm->TopMost = true;
			hudForm->ShowInTaskbar = false;
			hudForm->AutoScroll = true;
			hudForm->StartPosition = System::Windows::Forms::FormStartPosition::Manual;
			hudForm->Location = System::Drawing::Point(20, 20);
			hudForm->ClientSize = System::Drawing::Size(376, 656);
			hudForm->MinimumSize = System::Drawing::Size(320, 380);
			hudForm->BackColor = System::Drawing::Color::FromArgb(24, 24, 24);
			hudForm->Resize += gcnew System::EventHandler(this, &Form1::OnHudResize);

			hudLabel = gcnew System::Windows::Forms::Label();
			hudLabel->Location = System::Drawing::Point(12, 10);
			hudLabel->Size = System::Drawing::Size(348, 200);
			hudLabel->Anchor = AnchorStyles::Top | AnchorStyles::Left | AnchorStyles::Right;
			hudLabel->ForeColor = System::Drawing::Color::Lime;
			hudLabel->Font = gcnew System::Drawing::Font(L"Consolas", 8.8f);
			hudForm->Controls->Add(hudLabel);

			chkMockMode = gcnew CheckBox();
			chkMockMode->Text = L"啟用模擬模式 (Mock Mode)";
			chkMockMode->ForeColor = System::Drawing::Color::Gold;
			chkMockMode->Font = gcnew System::Drawing::Font(L"Microsoft JhengHei", 9.5f, FontStyle::Bold);
			chkMockMode->Location = System::Drawing::Point(12, 214);
			chkMockMode->Size = System::Drawing::Size(344, 28);
			chkMockMode->Anchor = AnchorStyles::Top | AnchorStyles::Left | AnchorStyles::Right;
			hudForm->Controls->Add(chkMockMode);

			tbCpu = AddSliderRow(L"CPU %", 248, 0, 100, 20);
			tbRam = AddSliderRow(L"RAM %", 282, 0, 100, 45);
			tbKpm = AddSliderRow(L"KPM", 316, 0, 150, 0);
			tbBat = AddSliderRow(L"Bat %", 350, 0, 100, 80);

			chkMockAC = gcnew CheckBox();
			chkMockAC->Text = L"充電中 (AC)";
			chkMockAC->Checked = false;
			chkMockAC->ForeColor = System::Drawing::Color::LightSkyBlue;
			chkMockAC->Font = gcnew System::Drawing::Font(L"Microsoft JhengHei", 9.0f);
			chkMockAC->Location = System::Drawing::Point(86, 380);
			chkMockAC->Size = System::Drawing::Size(200, 26);
			hudForm->Controls->Add(chkMockAC);

			tbTime = AddSliderRow(L"Time", 412, 0, 23, 14);

			int minWinT = canvasSize + 20;
			int maxWinT = (maxScreenY - 24 > minWinT + 20) ? (maxScreenY - 24) : (minWinT + 200);
			int initWinT = (minWinT + maxWinT) / 2;
			tbWinT = AddSliderRow(L"WinT", 446, minWinT, maxWinT, initWinT);
			tbWinT->Scroll += gcnew System::EventHandler(this, &Form1::OnWinTSliderScroll);

			chkMockWinValid = gcnew CheckBox();
			chkMockWinValid->Text = L"啟用模擬視窗頂緣 (模擬模式皆可站上)";
			chkMockWinValid->Checked = false;
			chkMockWinValid->ForeColor = System::Drawing::Color::LightGreen;
			chkMockWinValid->Font = gcnew System::Drawing::Font(L"Microsoft JhengHei", 8.6f);
			chkMockWinValid->Location = System::Drawing::Point(12, 478);
			chkMockWinValid->Size = System::Drawing::Size(348, 26);
			chkMockWinValid->Anchor = AnchorStyles::Top | AnchorStyles::Left | AnchorStyles::Right;
			hudForm->Controls->Add(chkMockWinValid);

			tbPing = AddSliderRow(L"Ping", 510, 0, 350, 25);

			chkMockOffline = gcnew CheckBox();
			chkMockOffline->Text = L"模擬斷網 (Offline)";
			chkMockOffline->Checked = false;
			chkMockOffline->ForeColor = System::Drawing::Color::Salmon;
			chkMockOffline->Font = gcnew System::Drawing::Font(L"Microsoft JhengHei", 9.0f);
			chkMockOffline->Location = System::Drawing::Point(86, 542);
			chkMockOffline->Size = System::Drawing::Size(220, 26);
			hudForm->Controls->Add(chkMockOffline);

			expMarkerPanel = gcnew Panel();
			expMarkerPanel->Location = System::Drawing::Point(84, 574);
			expMarkerPanel->Size = System::Drawing::Size(270, 24);
			expMarkerPanel->Anchor = AnchorStyles::Top | AnchorStyles::Left | AnchorStyles::Right;
			expMarkerPanel->BackColor = System::Drawing::Color::FromArgb(24, 24, 24);
			expMarkerPanel->Paint += gcnew System::Windows::Forms::PaintEventHandler(this, &Form1::OnExpMarkerPaint);
			hudForm->Controls->Add(expMarkerPanel);

			tbExp = AddSliderRow(L"EXP", 600, 0, 2000, 0);
			tbExp->Scroll += gcnew System::EventHandler(this, &Form1::OnExpSliderScroll);

			hudForm->Show();
		}

		System::Void OnMoveTimerTick(System::Object^ sender, System::EventArgs^ e)
		{
			if (pet == nullptr || brain == nullptr) return;

			float dt = 0.033f;
			System::Drawing::Rectangle workArea = System::Windows::Forms::Screen::PrimaryScreen->WorkingArea;
			float sz = static_cast<float>(canvasSize);

			if (monitor != nullptr) monitor->update(dt);

			PetSensorData sensor{};
			WindowRectData win{};
			int dispMin = 0, dispSec = 0;
			bool isMock = (chkMockMode != nullptr && chkMockMode->Checked);
			sensor.isMockMode = isMock;

			if (isMock) {
				sensor.cpu = static_cast<float>(tbCpu->Value);
				sensor.ram = static_cast<float>(tbRam->Value);
				sensor.kpm = static_cast<float>(tbKpm->Value);
				sensor.battery = tbBat->Value;
				sensor.hasBattery = true;
				sensor.isCharging = chkMockAC->Checked;
				sensor.hour = tbTime->Value;
				sensor.pingMs = chkMockOffline->Checked ? -1 : tbPing->Value;

				win.valid = chkMockWinValid->Checked;
				win.left = workArea.Right - 520;
				win.right = workArea.Right - 20;
				win.top = tbWinT->Value;
				win.bottom = workArea.Bottom;
			}
			else if (monitor != nullptr) {
				sensor.cpu = monitor->getCpuUsage();
				sensor.ram = monitor->getRamUsage();
				sensor.kpm = monitor->getKpm();
				sensor.battery = monitor->getBatteryPercent();
				sensor.hasBattery = monitor->getHasBattery();
				sensor.isCharging = monitor->getIsCharging();
				SystemTimeData t = monitor->getCurrentTime();
				sensor.hour = t.hour; dispMin = t.minute; dispSec = t.second;
				sensor.pingMs = (netMonitor != nullptr) ? netMonitor->getPingMs() : -2;

				win = monitor->getActiveWindow();
				if (System::Windows::Forms::Form::ActiveForm != nullptr) {
					if (hasLastWin) {
						win.valid = true;
						win.left = lastWinLeft;
						win.right = lastWinRight;
						win.top = lastWinTop;
					}
					else {
						win.valid = false;
					}
				}
				else if (win.valid) {
					lastWinLeft = win.left;
					lastWinRight = win.right;
					lastWinTop = win.top;
					hasLastWin = true;
				}
			}

			currentPingMs = sensor.pingMs;
			isChargingNow = sensor.hasBattery && sensor.isCharging;
			bool canFlyNow = brain->canFly();
			MegaForm activeMega = brain->getMegaForm();
			float activeWalkSpeed = 0.0f;

			if (!pet->getIsDragging()) {
				if (activeMega == MegaForm::MEGA_X) {
					isPerchedOnLevelBtn = false;
					isFalling = false;
					isPerching = false;
					isReturningHome = false;

					System::Drawing::Point cur = System::Windows::Forms::Cursor::Position;
					float hoverAngle = auraPulsePhase * 0.7f;
					float targetX = static_cast<float>(cur.X) + 75.0f + std::cos(hoverAngle) * 24.0f;
					float targetY = static_cast<float>(cur.Y) - sz * 0.65f + std::sin(hoverAngle * 1.4f) * 16.0f;

					if (targetX > workArea.Right - sz) targetX = static_cast<float>(cur.X) - sz - 55.0f;
					if (targetX < workArea.Left) targetX = static_cast<float>(workArea.Left);
					if (targetY < workArea.Top) targetY = static_cast<float>(workArea.Top);
					if (targetY > workArea.Bottom - sz) targetY = static_cast<float>(workArea.Bottom - sz);

					float dx = targetX - posX;
					float dy = targetY - posY;
					float dist = std::sqrt(dx * dx + dy * dy);
					if (std::abs(dx) > 6.0f) facingRight = (dx > 0.0f);

					if (dist > 4.0f) {
						float flySpd = std::fmin(460.0f, std::fmax(140.0f, dist * 3.8f));
						posX += (dx / dist) * flySpd * dt;
						posY += (dy / dist) * flySpd * dt;
						isMoving = true;
					}
					else {
						isMoving = false;
					}
					isFlyingToWindow = true;
					this->Location = System::Drawing::Point(static_cast<int>(posX), static_cast<int>(posY));
				}
				else if (activeMega == MegaForm::MEGA_Y) {
					isPerchedOnLevelBtn = false;
					isFalling = false;
					isPerching = false;
					isReturningHome = false;

					megaYRetargetTimer -= dt;
					float dx = megaYTargetX - posX;
					float dy = megaYTargetY - posY;
					float dist = std::sqrt(dx * dx + dy * dy);

					if (dist < 36.0f || megaYRetargetTimer <= 0.0f) {
						megaYTargetX = static_cast<float>(rng->Next(workArea.Left + 60, workArea.Right - canvasSize - 60));
						// 縮小垂直上下跨度，只在螢幕上方平緩滑翔，避免垂直上下俯衝
						megaYTargetY = static_cast<float>(rng->Next(workArea.Top + 70, workArea.Top + 210));
						megaYRetargetTimer = 4.5f;
						dx = megaYTargetX - posX;
						dy = megaYTargetY - posY;
						dist = std::sqrt(dx * dx + dy * dy);
					}

					if (dist > 1.0f) {
						const float skySpeed = 165.0f; // 放慢巡航速度
						float desiredVx = (dx / dist) * skySpeed;
						float desiredVy = (dy / dist) * skySpeed;
						// 加入慣性平滑轉向，不再瞬間急轉彎
						velX = velX * 0.90f + desiredVx * 0.10f;
						velY = velY * 0.90f + desiredVy * 0.10f;
						posX += velX * dt;
						posY += velY * dt;
						if (std::abs(velX) > 15.0f) facingRight = (velX > 0.0f);
					}
					isMoving = true;
					isFlyingToWindow = true;
					this->Location = System::Drawing::Point(static_cast<int>(posX), static_cast<int>(posY));
				}
				else if (isPerchedOnLevelBtn && levelForm != nullptr && levelForm->Visible) {
					float btnLeft = static_cast<float>(levelForm->Left);
					float btnRight = static_cast<float>(levelForm->Right);
					float btnW = btnRight - btnLeft;
					float btnTop = static_cast<float>(levelForm->Top);

					posY = btnTop - sz + 6.0f;
					if (btnW <= sz) {
						posX = btnLeft + (btnW - sz) * 0.5f;
					}
					else {
						if (posX < btnLeft) posX = btnLeft;
						if (posX > btnRight - sz) posX = btnRight - sz;
					}

					velX = 0.0f;
					velY = 0.0f;
					isMoving = false;
					isFalling = false;
					isFlyingToWindow = false;
					isPerching = true;
					isReturningHome = false;
					this->Location = System::Drawing::Point(static_cast<int>(posX), static_cast<int>(posY));
				}
				else {
					isPerchedOnLevelBtn = false;

					float minX = static_cast<float>(workArea.Right - 460);
					float maxX = static_cast<float>(workArea.Right - canvasSize - 10);
					float targetGroundY = static_cast<float>(workArea.Bottom);
					isPerching = false;

					if (minX < workArea.Left) minX = static_cast<float>(workArea.Left);

					bool hasSmallWin = win.valid &&
						win.top >= workArea.Top + canvasSize &&
						win.top <= workArea.Bottom - 20 &&
						(win.right - win.left) >= canvasSize + 24;

					bool isSleepingTime = (sensor.hour >= 22 || sensor.hour < 6);
					bool isTypingNow = (sensor.kpm >= 15.0f);
					bool isExhaustedNow = (sensor.hasBattery && sensor.battery < 20 && !sensor.isCharging);
					bool isOfflineNow = (sensor.pingMs == -1);

					bool canUseWindow = hasSmallWin && (
						isMock || (!isSleepingTime && !isTypingNow && !isExhaustedNow && !isOfflineNow)
						);

					if (canUseWindow) {
						float winMinX = static_cast<float>(win.left);
						float winMaxX = static_cast<float>(win.right) - sz;
						float winGroundPosY = static_cast<float>(win.top) - sz;

						bool alreadyOnWin = (
							!isFalling &&
							posX >= winMinX - 8.0f &&
							posX <= winMaxX + 8.0f &&
							std::abs(posY - winGroundPosY) <= 16.0f
							);

						if (alreadyOnWin) {
							isFlyingToWindow = false;
							isPerching = true;
							minX = winMinX;
							maxX = winMaxX;
							targetGroundY = static_cast<float>(win.top);
						}
						else if (!isFalling && canFlyNow) {
							isFlyingToWindow = true;
							float targetX = posX;
							if (targetX < winMinX + 10.0f) targetX = winMinX + 10.0f;
							if (targetX > winMaxX - 10.0f) targetX = winMaxX - 10.0f;
							float targetY = winGroundPosY;

							float dx = targetX - posX;
							float dy = targetY - posY;
							float dist = std::sqrt(dx * dx + dy * dy);
							if (std::abs(dx) > 4.0f) facingRight = (dx > 0.0f);

							const float flySpeed = 360.0f;
							if (dist <= flySpeed * dt + 2.0f) {
								posX = targetX;
								posY = targetY;
								velX = 0.0f;
								velY = 0.0f;
								isFlyingToWindow = false;
								isPerching = true;
								minX = winMinX;
								maxX = winMaxX;
								targetGroundY = static_cast<float>(win.top);
							}
							else {
								posX += (dx / dist) * flySpeed * dt;
								posY += (dy / dist) * flySpeed * dt;
								velX = 0.0f;
								velY = 0.0f;
							}
						}
						else if (isMock && !canFlyNow) {
							isFlyingToWindow = false;
							isPerching = true;
							minX = winMinX;
							maxX = winMaxX;
							targetGroundY = static_cast<float>(win.top);
							if (!isFalling && posY > winGroundPosY) {
								posY = winGroundPosY;
							}
						}
						else {
							isFlyingToWindow = false;
							float petCenterX = posX + sz * 0.5f;
							float petBottomY = posY + sz;
							if (petCenterX >= winMinX && petCenterX <= static_cast<float>(win.right) &&
								petBottomY <= static_cast<float>(win.top) + 48.0f && velY >= 0.0f) {
								minX = winMinX;
								maxX = winMaxX;
								targetGroundY = static_cast<float>(win.top);
								isPerching = true;
							}
						}
					}
					else {
						isFlyingToWindow = false;
					}

					if (!isFlyingToWindow) {
						float groundPosY = targetGroundY - sz;
						const float gravity = canFlyNow ? 420.0f : 1280.0f;
						const float maxFallSpeed = canFlyNow ? 240.0f : 920.0f;

						if (posY < groundPosY - 1.0f || velY < -1.0f) {
							float prevBottomY = posY + sz;
							isFalling = true;
							velY += gravity * dt;
							if (velY > maxFallSpeed) velY = maxFallSpeed;

							posX += velX * dt;
							posY += velY * dt;
							velX *= 0.985f;

							if (posX < workArea.Left) {
								posX = static_cast<float>(workArea.Left);
								velX = -velX * 0.6f;
								facingRight = true;
							}
							else if (posX > workArea.Right - canvasSize) {
								posX = static_cast<float>(workArea.Right - canvasSize);
								velX = -velX * 0.6f;
								facingRight = false;
							}
							if (posY < workArea.Top) {
								posY = static_cast<float>(workArea.Top);
								velY = std::abs(velY) * 0.4f;
							}

							if (velY >= 0.0f && levelForm != nullptr && levelForm->Visible) {
								float petCenterX = posX + sz * 0.5f;
								float curBottomY = posY + sz;
								float btnLeft = static_cast<float>(levelForm->Left);
								float btnRight = static_cast<float>(levelForm->Right);
								float btnTop = static_cast<float>(levelForm->Top);

								if (petCenterX >= btnLeft - 14.0f && petCenterX <= btnRight + 14.0f &&
									prevBottomY <= btnTop + 26.0f && curBottomY >= btnTop - 4.0f) {
									isPerchedOnLevelBtn = true;
									isFalling = false;
									isPerching = true;
									velX = 0.0f;
									velY = 0.0f;
									posY = btnTop - sz + 6.0f;
								}
							}

							if (!isPerchedOnLevelBtn && posY >= groundPosY) {
								posY = groundPosY;
								velY = 0.0f;
								velX = 0.0f;
								isFalling = false;
							}
						}
						else {
							posY = groundPosY;
							velY = 0.0f;
							velX = 0.0f;
							isFalling = false;
						}

						PetState curSt = brain->getState();
						float speed = brain->getMoveSpeed();
						prevPosX = posX;
						isReturningHome = false;

						bool lagFreeze = false;
						if (curSt == PetState::NET_LAG) {
							lagStutterTimer += dt;
							if (std::fmod(lagStutterTimer, 0.55f) > 0.28f) {
								lagFreeze = true;
							}
						}

						if (!isFalling && !isPerchedOnLevelBtn && !lagFreeze) {
							if (posX < minX - 2.0f) {
								isReturningHome = true;
								facingRight = true;
								float returnSpeed = 0.0f;
								if (curSt == PetState::BAT_CRITICAL) returnSpeed = 26.0f;
								else if (curSt == PetState::IDLE) returnSpeed = 100.0f;
								else if (speed > 0.1f) returnSpeed = speed * 1.2f;

								posX += returnSpeed * dt;
								if (posX > minX) posX = minX;
								activeWalkSpeed = returnSpeed;
							}
							else if (posX > maxX + 2.0f) {
								isReturningHome = true;
								facingRight = false;
								float returnSpeed = 0.0f;
								if (curSt == PetState::BAT_CRITICAL) returnSpeed = 26.0f;
								else if (curSt == PetState::IDLE) returnSpeed = 100.0f;
								else if (speed > 0.1f) returnSpeed = speed * 1.2f;

								posX -= returnSpeed * dt;
								if (posX < maxX) posX = maxX;
								activeWalkSpeed = returnSpeed;
							}
							else if (speed > 0.1f) {
								float dir = facingRight ? 1.0f : -1.0f;
								posX += dir * speed * dt;
								if (posX >= maxX) {
									posX = maxX;
									facingRight = false;
								}
								else if (posX <= minX) {
									posX = minX;
									facingRight = true;
								}
								activeWalkSpeed = speed;
							}

							if (posX < workArea.Left) posX = static_cast<float>(workArea.Left);
							if (posX > workArea.Right - canvasSize) posX = static_cast<float>(workArea.Right - canvasSize);
						}

						isMoving = (!isFalling && !isPerchedOnLevelBtn && std::abs(posX - prevPosX) > 0.05f);
					}
					else {
						isMoving = false;
						isFalling = false;
						isReturningHome = false;
					}

					this->Location = System::Drawing::Point(static_cast<int>(posX), static_cast<int>(posY));
				}
			}
			else {
				isMoving = false;
				isFalling = false;
				isFlyingToWindow = false;
				isPerching = false;
				isReturningHome = false;
			}

			sensor.isDragging = pet->getIsDragging();
			sensor.isFalling = isFalling;
			sensor.isFlyingToWindow = isFlyingToWindow;
			sensor.isPerching = isPerching;
			sensor.isMoving = isMoving;
			brain->update(dt, sensor);

			UpdateAuraAndEmbers(dt, workArea);

			int curExpInt = static_cast<int>(brain->getExp());
			int curStageInt = static_cast<int>(brain->getStage());
			int curMegaInt = static_cast<int>(brain->getMegaForm());
			int curMegaSec = static_cast<int>(std::ceil(brain->getMegaRemaining()));

			if (tbExp != nullptr && !tbExp->Focused) {
				if (curExpInt >= tbExp->Minimum && curExpInt <= tbExp->Maximum && tbExp->Value != curExpInt) {
					tbExp->Value = curExpInt;
				}
			}

			if (levelPanel != nullptr &&
				(curExpInt != lastDisplayedExp || curStageInt != lastDisplayedStage ||
					curMegaInt != lastDisplayedMega || curMegaSec != lastDisplayedMegaSec)) {
				lastDisplayedExp = curExpInt;
				lastDisplayedStage = curStageInt;
				lastDisplayedMega = curMegaInt;
				lastDisplayedMegaSec = curMegaSec;
				levelPanel->Invalidate();
			}

			snorePhase += dt * 2.2f;
			sparkPhase += dt * 6.0f;
			strugglePhase += dt * 22.0f;
			if (isMoving) {
				float strideRate = std::fmax(3.6f, activeWalkSpeed * 0.11f);
				walkCyclePhase += dt * strideRate;
			}

			frameTimer += dt;
			if (frameTimer >= brain->getAnimInterval()) {
				frameTimer = 0.0f;
				frameIndex = (frameIndex + 1) % 2;
				megaStepIndex = (megaStepIndex + 1) % 4;
			}

			if (hudLabel != nullptr) {
				String^ batStr = sensor.hasBattery
					? String::Format("{0}% ({1})", sensor.battery, sensor.isCharging ? "AC ⚡" : "Bat")
					: "No Bat";
				String^ netStr;
				if (sensor.pingMs == -2) netStr = L"Init...";
				else if (sensor.pingMs < 0) netStr = L"OFFLINE!";
				else if (sensor.pingMs >= 150) netStr = String::Format(L"{0} ms (LAG)", sensor.pingMs);
				else netStr = String::Format(L"{0} ms (OK)", sensor.pingMs);

				String^ stageStr = gcnew String(brain->getStageName());
				String^ stateStr = gcnew String(brain->getStateName());
				if (isPerchedOnLevelBtn) {
					stateStr = stateStr + L" [ON BTN]";
				}
				else if (isReturningHome) {
					stateStr = stateStr + (brain->getState() == PetState::BAT_CRITICAL ? L" [蹣跚回巢]" : L" [回範圍中]");
				}

				String^ newHudText = String::Format(
					"[{0}] {1}\nStage: {2} (EXP: {3:F0})\nCPU  : {4:F1}%\nRAM  : {5:F1}%\nKPM  : {6:F1}\nBat  : {7}\nNet  : {8}\nTime : {9:D2}:{10:D2}:{11:D2} | WinT: {12}",
					isMock ? L"MOCK" : L"REAL",
					stateStr,
					stageStr, brain->getExp(),
					sensor.cpu, sensor.ram, sensor.kpm,
					batStr, netStr, sensor.hour, dispMin, dispSec,
					win.valid ? win.top : -1
				);

				if (hudLabel->Text != newHudText) {
					hudLabel->Text = newHudText;
				}
			}

			this->Invalidate();
		}

		System::Void OnPetMouseDown(System::Object^ sender, System::Windows::Forms::MouseEventArgs^ e)
		{
			if (pet == nullptr) return;
			if (e->Button == System::Windows::Forms::MouseButtons::Left) {
				pet->setDragging(true);
				isFlyingToWindow = false;
				isPerchedOnLevelBtn = false;
				velX = 0.0f; velY = 0.0f;
				throwVx = 0.0f; throwVy = 0.0f;
				dragOffset = e->Location;
				dragStartScreen = System::Windows::Forms::Cursor::Position;
				lastDragScreen = dragStartScreen;
				this->Invalidate();
			}
		}

		System::Void OnPetMouseMove(System::Object^ sender, System::Windows::Forms::MouseEventArgs^ e)
		{
			if (pet == nullptr || !pet->getIsDragging()) return;

			System::Drawing::Point cur = System::Windows::Forms::Cursor::Position;
			float instVx = static_cast<float>(cur.X - lastDragScreen.X) * 24.0f;
			float instVy = static_cast<float>(cur.Y - lastDragScreen.Y) * 24.0f;
			throwVx = throwVx * 0.5f + instVx * 0.5f;
			throwVy = throwVy * 0.5f + instVy * 0.5f;
			lastDragScreen = cur;

			posX = static_cast<float>(cur.X - dragOffset.X);
			posY = static_cast<float>(cur.Y - dragOffset.Y);
			this->Location = System::Drawing::Point(static_cast<int>(posX), static_cast<int>(posY));
		}

		System::Void OnPetMouseUp(System::Object^ sender, System::Windows::Forms::MouseEventArgs^ e)
		{
			if (pet == nullptr) return;
			if (e->Button == System::Windows::Forms::MouseButtons::Left) {
				pet->setDragging(false);
				System::Drawing::Point cur = System::Windows::Forms::Cursor::Position;
				int dx = std::abs(cur.X - dragStartScreen.X);
				int dy = std::abs(cur.Y - dragStartScreen.Y);

				if (dx < 6 && dy < 6) {
					if (brain != nullptr) {
						brain->triggerPetted();
						if (brain->getMegaForm() != MegaForm::NONE) {
							// 每次點擊皆重新觸發全螢幕衝擊波
							System::Drawing::Rectangle workArea = System::Windows::Forms::Screen::PrimaryScreen->WorkingArea;
							burstWaveTimer = 0.85f;
							burstOriginX = posX + canvasSize * 0.5f - workArea.Left;
							burstOriginY = posY + canvasSize * 0.5f - workArea.Top;
						}
					}
					velY = -160.0f;
				}
				else if (brain != nullptr && brain->getMegaForm() == MegaForm::NONE) {
					if (levelForm != nullptr && levelForm->Visible) {
						float sz = static_cast<float>(canvasSize);
						float petCenterX = posX + sz * 0.5f;
						float petBottomY = posY + sz;
						float btnLeft = static_cast<float>(levelForm->Left);
						float btnRight = static_cast<float>(levelForm->Right);
						float btnTop = static_cast<float>(levelForm->Top);

						if (petCenterX >= btnLeft - 14.0f && petCenterX <= btnRight + 14.0f &&
							std::abs(petBottomY - btnTop) <= 36.0f && std::abs(throwVy) < 220.0f) {
							isPerchedOnLevelBtn = true;
							velX = 0.0f;
							velY = 0.0f;
							return;
						}
					}

					velX = std::fmax(-600.0f, std::fmin(600.0f, throwVx));
					velY = std::fmax(-600.0f, std::fmin(350.0f, throwVy));
					if (std::abs(velX) > 20.0f) facingRight = (velX > 0.0f);
				}
			}
		}

		System::Void OnPetDragEnter(System::Object^ sender, System::Windows::Forms::DragEventArgs^ e)
		{
			if (e->Data->GetDataPresent(DataFormats::FileDrop)) e->Effect = DragDropEffects::Move;
			else e->Effect = DragDropEffects::None;
		}

		System::Void OnPetDragDrop(System::Object^ sender, System::Windows::Forms::DragEventArgs^ e)
		{
			if (!e->Data->GetDataPresent(DataFormats::FileDrop)) return;
			array<String^>^ files = safe_cast<array<String^>^>(e->Data->GetData(DataFormats::FileDrop));
			bool anyRecycled = false;

			for each (String ^ path in files) {
				IntPtr ptr = System::Runtime::InteropServices::Marshal::StringToHGlobalUni(path);
				const wchar_t* wpath = static_cast<const wchar_t*>(ptr.ToPointer());
				if (RecycleFileSafe(wpath)) anyRecycled = true;
				System::Runtime::InteropServices::Marshal::FreeHGlobal(ptr);
			}

			if (anyRecycled && brain != nullptr) {
				brain->triggerEating();
				velY = -150.0f;
			}
		}

	protected:
		virtual void OnPaint(System::Windows::Forms::PaintEventArgs^ e) override
		{
			System::Windows::Forms::Form::OnPaint(e);
			if (pet == nullptr || brain == nullptr || !pet->isactive() || stageSprites == nullptr) return;

			Graphics^ g = e->Graphics;
			g->SmoothingMode = System::Drawing::Drawing2D::SmoothingMode::None;
			g->InterpolationMode = System::Drawing::Drawing2D::InterpolationMode::NearestNeighbor;
			g->PixelOffsetMode = System::Drawing::Drawing2D::PixelOffsetMode::None;
			g->TextRenderingHint = System::Drawing::Text::TextRenderingHint::SingleBitPerPixelGridFit;

			int w = this->ClientSize.Width;
			int h = this->ClientSize.Height;

			MegaForm mf = brain->getMegaForm();
			PetState st = brain->getState();

			if (mf != MegaForm::NONE) {
				MegaSprites^ ms = (mf == MegaForm::MEGA_X) ? megaXSprites : megaYSprites;
				System::Drawing::Bitmap^ mFrame = nullptr;

				if (ms != nullptr) {
					if (brain->isMegaBursting() && ms->burst != nullptr) {
						mFrame = ms->burst;
					}
					else if (ms->fly != nullptr) {
						mFrame = ms->fly[megaStepIndex % 4];
					}
					else if (ms->idle != nullptr) {
						mFrame = ms->idle[frameIndex % 2];
					}
				}

				if (mFrame != nullptr) {
					float floatAmp = (mf == MegaForm::MEGA_Y) ? 1.5f : 3.0f;
					int floatY = static_cast<int>(std::round(std::sin(auraPulsePhase * 0.9f) * floatAmp));
					int drawX = (w - megaDrawSize) / 2;
					int drawY = (h - megaDrawSize) / 2 + 8 + floatY;

					// 爆焰必殺期間於寵物身後畫出雙層能量光環
					if (brain->isMegaBursting()) {
						System::Drawing::Pen^ ringOuter = gcnew System::Drawing::Pen(
							(mf == MegaForm::MEGA_X) ? System::Drawing::Color::DeepSkyBlue : System::Drawing::Color::Orange,
							3.0f
						);
						System::Drawing::Pen^ ringInner = gcnew System::Drawing::Pen(
							(mf == MegaForm::MEGA_X) ? System::Drawing::Color::Cyan : System::Drawing::Color::Gold,
							1.5f
						);
						int r = 54 + (megaStepIndex % 3) * 14;
						g->DrawEllipse(ringOuter, w / 2 - r, h / 2 - r, r * 2, r * 2);
						g->DrawEllipse(ringInner, w / 2 - r + 8, h / 2 - r + 8, (r - 8) * 2, (r - 8) * 2);
						delete ringOuter;
						delete ringInner;
					}

					if (facingRight) {
						g->TranslateTransform(static_cast<float>(w), 0.0f);
						g->ScaleTransform(-1.0f, 1.0f);
						g->DrawImage(mFrame, drawX, drawY, megaDrawSize, megaDrawSize);
						g->ResetTransform();
					}
					else {
						g->DrawImage(mFrame, drawX, drawY, megaDrawSize, megaDrawSize);
					}

					// 角色四周動態躍動火星
					System::Drawing::SolidBrush^ emberBrush = gcnew System::Drawing::SolidBrush(
						(mf == MegaForm::MEGA_X) ? System::Drawing::Color::Cyan : System::Drawing::Color::Orange
					);
					for (int k = 0; k < 8; ++k) {
						float ang = auraPulsePhase * 1.8f + k * 0.785f;
						int ex = w / 2 + static_cast<int>(std::cos(ang) * (60 + (k % 3) * 12));
						int ey = h / 2 + static_cast<int>(std::sin(ang * 1.3f) * 48) - (megaStepIndex * 3);
						if (ex >= 2 && ex <= w - 6 && ey >= 24 && ey <= h - 6) {
							g->FillEllipse(emberBrush, ex, ey, 4, 4);
						}
					}
					delete emberBrush;

					// 修正頭頂字體裁切問題：精準置中＋深色發光微光底框
					System::Drawing::Font^ mfFont = gcnew System::Drawing::Font(L"Consolas", 8.5f, FontStyle::Bold);
					String^ tagTxt;
					if (brain->isMegaBursting()) {
						tagTxt = (mf == MegaForm::MEGA_X) ? L"BLUE FLARE!!" : L"SOLAR BLAST!!";
					}
					else {
						tagTxt = (mf == MegaForm::MEGA_X) ? L"MEGA X [EXP x3]" : L"MEGA Y [SUN]";
					}

					System::Drawing::SizeF tSz = g->MeasureString(tagTxt, mfFont);
					int padX = 6;
					int boxW = static_cast<int>(std::ceil(tSz.Width)) + padX * 2;
					if (boxW > w - 4) boxW = w - 4;
					int boxX = (w - boxW) / 2;
					int boxH = 18;
					System::Drawing::Rectangle tagBox(boxX, 2, boxW, boxH);

					System::Drawing::SolidBrush^ tagBg = gcnew System::Drawing::SolidBrush(
						(mf == MegaForm::MEGA_X) ? System::Drawing::Color::FromArgb(14, 26, 52) : System::Drawing::Color::FromArgb(52, 28, 10)
					);
					System::Drawing::Pen^ tagBorder = gcnew System::Drawing::Pen(
						(mf == MegaForm::MEGA_X) ? System::Drawing::Color::Cyan : System::Drawing::Color::Gold,
						1.5f
					);
					g->FillRectangle(tagBg, tagBox);
					g->DrawRectangle(tagBorder, tagBox);

					System::Drawing::StringFormat^ tagSf = gcnew System::Drawing::StringFormat();
					tagSf->Alignment = System::Drawing::StringAlignment::Center;
					tagSf->LineAlignment = System::Drawing::StringAlignment::Center;
					g->DrawString(
						tagTxt,
						mfFont,
						(mf == MegaForm::MEGA_X) ? Brushes::Cyan : Brushes::Gold,
						System::Drawing::RectangleF(static_cast<float>(tagBox.X), static_cast<float>(tagBox.Y), static_cast<float>(tagBox.Width), static_cast<float>(tagBox.Height)),
						tagSf
					);

					delete tagSf;
					delete tagBg;
					delete tagBorder;
					delete mfFont;
					return;
				}
			}

			int stIdx = static_cast<int>(brain->getStage());
			if (stIdx < 0 || stIdx > 2) stIdx = 0;
			StageSprites^ sp = stageSprites[stIdx];
			if (sp == nullptr || sp->idle == nullptr) sp = stageSprites[2];

			int walkIdx = static_cast<int>(std::fmod(walkCyclePhase * 0.6366f, 4.0f));
			if (walkIdx < 0) walkIdx = 0;

			System::Drawing::Bitmap^ frame = sp->idle;

			switch (st) {
			case PetState::DRAGGED:
				frame = (sp->dragged != nullptr && sp->dragged[frameIndex] != nullptr) ? sp->dragged[frameIndex] : sp->idle;
				break;
			case PetState::FLYING_TO_WINDOW:
			case PetState::FALLING:
				frame = (sp->fly != nullptr && sp->fly[frameIndex] != nullptr) ? sp->fly[frameIndex] : sp->dragged[0];
				break;
			case PetState::PETTED:
				frame = (sp->petted != nullptr) ? sp->petted : sp->idle;
				break;
			case PetState::EATING:
				frame = (sp->eating != nullptr) ? sp->eating : sp->idle;
				break;
			case PetState::NET_OFFLINE:
				frame = (sp->lag != nullptr) ? sp->lag : sp->idle;
				break;
			case PetState::NET_LAG:
				frame = isMoving ? sp->walk[walkIdx] : ((sp->lag != nullptr) ? sp->lag : sp->idle);
				break;
			case PetState::SLEEP:
				frame = (sp->sleep != nullptr) ? sp->sleep : sp->idle;
				break;
			case PetState::CHARGING:
				frame = (sp->charging != nullptr) ? sp->charging : sp->idle;
				break;
			case PetState::MORNING:
				frame = isMoving ? sp->walk[walkIdx] : ((sp->morning != nullptr) ? sp->morning : sp->idle);
				break;
			case PetState::EVENING:
				frame = isMoving ? sp->walk[walkIdx] : ((sp->evening != nullptr) ? sp->evening : sp->idle);
				break;
			case PetState::BAT_LOW:
				frame = isMoving ? sp->walk[walkIdx] : ((sp->batLow != nullptr) ? sp->batLow : sp->idle);
				break;
			case PetState::BAT_CRITICAL:
				if (isReturningHome && isMoving) frame = sp->walk[walkIdx];
				else frame = (sp->batCritical != nullptr) ? sp->batCritical : sp->idle;
				break;
			case PetState::OVERHEAT:
				frame = (sp->overheat != nullptr && sp->overheat[frameIndex] != nullptr) ? sp->overheat[frameIndex] : sp->walk[walkIdx];
				break;
			case PetState::OVERLOAD:
				frame = (sp->overload != nullptr && sp->overload[frameIndex] != nullptr) ? sp->overload[frameIndex] : sp->walk[walkIdx];
				break;
			case PetState::TYPING_SLOW:
				frame = (sp->typingSlow != nullptr && sp->typingSlow[frameIndex] != nullptr) ? sp->typingSlow[frameIndex] : sp->idle;
				break;
			case PetState::TYPING_FAST:
				frame = (sp->typingFast != nullptr && sp->typingFast[frameIndex] != nullptr) ? sp->typingFast[frameIndex] : sp->idle;
				break;
			case PetState::TYPING_FEVER:
				frame = (sp->typingFever != nullptr && sp->typingFever[frameIndex] != nullptr) ? sp->typingFever[frameIndex] : sp->idle;
				break;
			case PetState::WALK:
			case PetState::PERCH:
				frame = isMoving ? sp->walk[walkIdx] : sp->idle;
				break;
			default:
				if (isMoving) frame = sp->walk[walkIdx];
				break;
			}

			if (frame == nullptr) {
				g->FillEllipse(Brushes::Cyan, 10, 10, w - 20, h - 20);
				return;
			}

			int offsetX = 0;
			int offsetY = 0;
			if (st == PetState::DRAGGED) {
				offsetX = static_cast<int>(std::round(std::sin(strugglePhase * 1.9f) * 3.0f));
				offsetY = static_cast<int>(std::round(std::cos(strugglePhase * 2.5f) * 2.0f));
			}
			else if (isMoving) {
				float amp = (st == PetState::BAT_CRITICAL) ? 2.0f : 4.0f;
				offsetY = static_cast<int>(-std::abs(std::sin(walkCyclePhase)) * amp);
			}
			else if (st == PetState::SLEEP) {
				offsetY = (std::sin(snorePhase) > 0.35f) ? -2 : 0;
			}
			else if (st == PetState::TYPING_FEVER) {
				offsetY = (frameIndex == 0) ? -2 : 0;
			}
			else if (isPerchedOnLevelBtn) {
				offsetY = (std::sin(snorePhase * 1.4f) > 0.3f) ? -2 : 0;
			}

			int drawX = (w - spriteDrawSize) / 2 + offsetX;
			int drawY = (h - spriteDrawSize - 6) + offsetY;

			if (facingRight) {
				g->TranslateTransform(static_cast<float>(w), 0.0f);
				g->ScaleTransform(-1.0f, 1.0f);
				g->DrawImage(frame, drawX, drawY, spriteDrawSize, spriteDrawSize);
				g->ResetTransform();
			}
			else {
				g->DrawImage(frame, drawX, drawY, spriteDrawSize, spriteDrawSize);
			}

			if (brain->isJustEvolved()) {
				System::Drawing::Font^ f = gcnew System::Drawing::Font(L"Consolas", 11.5f, FontStyle::Bold);
				g->DrawString(L"EVOLVED!", f, Brushes::Gold, static_cast<float>(w / 2 - 38), 2.0f);
				delete f;
			}
			else if (st == PetState::DRAGGED) {
				System::Drawing::Font^ f = gcnew System::Drawing::Font(L"Consolas", 12.0f, FontStyle::Bold);
				g->DrawString((frameIndex == 0) ? L"!!" : L"!?", f, Brushes::OrangeRed, static_cast<float>(w - 38 + offsetX), static_cast<float>(4 + offsetY));
				delete f;
			}
			else if (st == PetState::NET_OFFLINE) {
				System::Drawing::Font^ f = gcnew System::Drawing::Font(L"Consolas", 10.0f, FontStyle::Bold);
				g->DrawString((frameIndex == 0) ? L"NO NET!" : L"OFFLINE", f, Brushes::Red, static_cast<float>(w / 2 - 30), 2.0f);
				delete f;
			}
			else if (st == PetState::NET_LAG) {
				System::Drawing::Font^ f = gcnew System::Drawing::Font(L"Consolas", 10.0f, FontStyle::Bold);
				String^ lagTxt = String::Format(L"LAG {0}ms", currentPingMs);
				g->DrawString(lagTxt, f, Brushes::Gold, static_cast<float>(w / 2 - 36), 2.0f);
				delete f;
			}
			else if (st == PetState::SLEEP) {
				int snoreStep = static_cast<int>(std::fmod(snorePhase * 0.7f, 3.0f));
				String^ zText = (snoreStep == 0) ? L"z" : ((snoreStep == 1) ? L"zZ" : L"zZZ");
				int zFloatY = 10 - snoreStep * 3;
				System::Drawing::Font^ f = gcnew System::Drawing::Font(L"Consolas", 11.5f, FontStyle::Bold);
				g->DrawString(zText, f, Brushes::LightSkyBlue, static_cast<float>(w - 46), static_cast<float>(zFloatY));
				delete f;
			}
			else if (st == PetState::PETTED) {
				System::Drawing::Font^ f = gcnew System::Drawing::Font(L"Segoe UI", 15.0f, FontStyle::Bold);
				g->DrawString(L"♥", f, Brushes::DeepPink, static_cast<float>(w / 2 - 10), 2.0f);
				delete f;
			}
			else if (st == PetState::EATING) {
				System::Drawing::Font^ f = gcnew System::Drawing::Font(L"Consolas", 10.5f, FontStyle::Bold);
				g->DrawString(L"YUM!", f, Brushes::Gold, static_cast<float>(w / 2 - 20), 2.0f);
				delete f;
			}
			else if (st == PetState::TYPING_FEVER) {
				System::Drawing::Font^ f = gcnew System::Drawing::Font(L"Consolas", 10.0f, FontStyle::Bold);
				g->DrawString(L"FIRE!", f, Brushes::OrangeRed, static_cast<float>(w / 2 - 22), 2.0f);
				delete f;
			}
			else if (st == PetState::BAT_CRITICAL && isReturningHome) {
				System::Drawing::Font^ f = gcnew System::Drawing::Font(L"Consolas", 9.5f, FontStyle::Bold);
				g->DrawString(L"...", f, Brushes::LightGray, static_cast<float>(w / 2 - 12), 4.0f);
				delete f;
			}
			else if (isChargingNow && st != PetState::FALLING && st != PetState::FLYING_TO_WINDOW) {
				int boltY = (std::sin(sparkPhase) > 0.0f) ? 3 : 6;
				System::Drawing::Font^ f = gcnew System::Drawing::Font(L"Segoe UI Symbol", 12.0f, FontStyle::Bold);
				g->DrawString(L"⚡", f, Brushes::Gold, static_cast<float>(w - 30), static_cast<float>(boltY));
				delete f;
			}
		}

#pragma region Windows Form Designer generated code
		void InitializeComponent(void)
		{
			this->components = gcnew System::ComponentModel::Container();
			this->Size = System::Drawing::Size(300, 300);
			this->Text = L"Form1";
			this->Padding = System::Windows::Forms::Padding(0);
			this->AutoScaleMode = System::Windows::Forms::AutoScaleMode::Font;
		}
#pragma endregion
	};
}