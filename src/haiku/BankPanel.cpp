// The Bank tab: the original's Bank screen, loans and insurance, as two
// instrument insets with seven-segment readouts
#include <GridLayout.h>
#include <LayoutBuilder.h>
#include <Window.h>

#include <algorithm>
#include <string>

#include "Hooks.h"
#include "Messages.h"
#include "Panel.h"
#include "Skin.h"
#include "Game.h"

using namespace Skin;

namespace {

enum Action { kGetLoan, kPayBack, kInsurance };


Label*
Caption(const char* text)
{
	Label* view = new Label("caption", text, kStyleEngraved);
	view->SetExplicitAlignment(BAlignment(B_ALIGN_LEFT, B_ALIGN_VERTICAL_CENTER));
	return view;
}


Label*
Unit(const char* text)
{
	Label* view = new Label("unit", text, kStyleEngraved);
	view->SetExplicitAlignment(BAlignment(B_ALIGN_LEFT, B_ALIGN_VERTICAL_CENTER));
	return view;
}


class BankPanel : public Panel {
public:
						BankPanel();

	virtual	void		AttachedToWindow();
	virtual	void		MessageReceived(BMessage* message);
	virtual	void		UpdateFromGame();
	virtual	int			HelpString() const { return BankString; }

private:
			Key*		_Key(const char* label, Action action, KeyColor color);
			void		_Act(Action action);
			void		_GetLoan();
			void		_PayBack();

			InsetView*	fLoan;
			InsetView*	fInsuranceInset;
			SevenSegmentView*	fDebt;
			SevenSegmentView*	fMaxLoan;
			SevenSegmentView*	fShipValue;
			SevenSegmentView*	fNoClaim;
			Label*		fNoClaimNote;
			SevenSegmentView*	fCosts;
			SevenSegmentView*	fCash;
			Key*		fGetLoan;
			Key*		fPayBack;
			Key*		fInsurance;
};


BankPanel::BankPanel()
	:
	Panel("Bank")
{
	fDebt = new SevenSegmentView("debt", 6, kRed, 22);
	fMaxLoan = new SevenSegmentView("maximum loan", 6, kAmber, 22);
	fShipValue = new SevenSegmentView("ship value", 7, kCyan, 22);
	fNoClaim = new SevenSegmentView("no-claim", 2, kGreen, 22);
	fNoClaimNote = new Label("note", "", kStyleSoft);
	fCosts = new SevenSegmentView("costs", 5, kAmber, 22);
	fCash = new SevenSegmentView("cash", 6, kGreen, 24);
	fGetLoan = _Key("Get loan" B_UTF8_ELLIPSIS, kGetLoan, kKeyGreen);
	fPayBack = _Key("Pay back" B_UTF8_ELLIPSIS, kPayBack, kKeyAmber);
	fInsurance = _Key("Stop insurance", kInsurance, kKeyRed);

	fLoan = new InsetView("loan", "Loan");
	BLayoutBuilder::Grid<>(fLoan, Px(10), Px(8))
		.SetInsets(Px(16), fLoan->TitleHeight() + Px(2), Px(16), Px(14))
		.Add(Caption("Current debt:"), 0, 0)
		.Add(fDebt, 1, 0)
		.Add(Unit("cr."), 2, 0)
		.Add(Caption("Maximum loan:"), 0, 1)
		.Add(fMaxLoan, 1, 1)
		.Add(Unit("cr."), 2, 1)
		.AddGlue(3, 0)
		.AddGroup(B_HORIZONTAL, Px(8), 0, 2, 4)
			.Add(fGetLoan)
			.Add(fPayBack)
			.AddGlue()
		.End()
		.SetColumnWeight(3, 1);

	fInsuranceInset = new InsetView("insurance", "Insurance");
	BLayoutBuilder::Grid<>(fInsuranceInset, Px(10), Px(8))
		.SetInsets(Px(16), fInsuranceInset->TitleHeight() + Px(2), Px(16), Px(14))
		.Add(Caption("Current ship:"), 0, 0)
		.Add(fShipValue, 1, 0)
		.Add(Unit("cr."), 2, 0)
		.Add(Caption("No-claim:"), 0, 1)
		.AddGroup(B_HORIZONTAL, Px(8), 1, 1, 3)
			.Add(fNoClaim)
			.Add(Unit("%"))
			.Add(fNoClaimNote)
			.AddGlue()
		.End()
		.Add(Caption("Costs:"), 0, 2)
		.Add(fCosts, 1, 2)
		.Add(Unit("cr. daily"), 2, 2)
		.AddGlue(3, 0)
		.AddGroup(B_HORIZONTAL, Px(8), 0, 3, 4)
			.Add(fInsurance)
			.AddGlue()
		.End()
		.SetColumnWeight(3, 1);
	// The readouts line up on their right edge
	BView* readouts[] = { fDebt, fMaxLoan, fShipValue, fCosts };
	for (BView* readout : readouts)
		readout->SetExplicitAlignment(BAlignment(B_ALIGN_RIGHT, B_ALIGN_VERTICAL_CENTER));

	Label* cashLabel = new Label("cash label", "Cash", kStyleEngraved);
	BLayoutBuilder::Group<>(this, B_VERTICAL, Px(12))
		.SetInsets(Px(16), Px(18), Px(16), Px(18))
		.Add(fLoan)
		.Add(fInsuranceInset)
		.AddGlue()
		.AddGroup(B_HORIZONTAL, Px(6))
			.AddGlue()
			.Add(cashLabel)
			.Add(fCash)
			.Add(Unit("cr."))
		.End();
}


Key*
BankPanel::_Key(const char* label, Action action, KeyColor color)
{
	BMessage* message = new BMessage(kMsgPanelButton);
	message->AddInt32("action", action);
	Key* key = new Key(label, message, color);
	key->SetExplicitMinSize(BSize(Px(130), B_SIZE_UNSET));
	key->SetExplicitMaxSize(BSize(Px(130), B_SIZE_UNSET));
	return key;
}


void
BankPanel::AttachedToWindow()
{
	Panel::AttachedToWindow();
	fGetLoan->SetTarget(this);
	fPayBack->SetTarget(this);
	fInsurance->SetTarget(this);
	UpdateFromGame();
}


void
BankPanel::MessageReceived(BMessage* message)
{
	if (message->what == kMsgPanelButton) {
		_Act((Action)message->GetInt32("action", 0));
		Window()->PostMessage(kMsgUpdate);
		return;
	}
	Panel::MessageReceived(message);
}


// The original's BankFormHandleEvent
void
BankPanel::_Act(Action action)
{
	CoreLocker lock(gCoreLock);
	switch (action) {
		case kGetLoan:
			if (Debt >= MaxLoan()) {
				FrmAlert(DebtTooHighAlert);
				break;
			}
			_GetLoan();
			break;
		case kPayBack:
			if (Debt <= 0) {
				FrmAlert(NoDebtAlert);
				break;
			}
			_PayBack();
			break;
		case kInsurance:
			if (!Insurance) {
				if (!EscapePod) {
					FrmAlert(NoEscapePodAlert);
					break;
				}
				Insurance = true;
			} else {
				if (FrmAlert(StopInsuranceAlert) == StopInsuranceNo)
					break;
				Insurance = false;
				NoClaim = 0;
			}
			break;
	}
}


void
BankPanel::_GetLoan()
{
	FormPtr form = FrmInitForm(GetLoanForm);
	Handle amountH = SetField(form, GetLoanGetLoanField, (char*)"", 6, true);

	StrCopy(SBuf, "You can borrow up to ");
	StrIToA(SBuf2, MaxLoan() - Debt);
	StrCat(SBuf, SBuf2);
	StrCat(SBuf, " credits.");
	setLabelText(form, GetLoanMaxLoanLabel, SBuf);

	int button = FrmDoDialog(form);

	GetField(form, GetLoanGetLoanField, SBuf, amountH);
	long amount = SBuf[0] == '\0' ? 0 : StrAToI(SBuf);
	FrmDeleteForm(form);

	if (button == GetLoanEverythingButton)
		GetLoan(MaxLoan());
	else if (button != GetLoanNothingButton)
		GetLoan(amount);
}


void
BankPanel::_PayBack()
{
	FormPtr form = FrmInitForm(PayBackForm);
	Handle amountH = SetField(form, PayBackPayBackField, (char*)"", 6, true);

	StrCopy(SBuf, "You have a debt of ");
	StrIToA(SBuf2, Debt);
	StrCat(SBuf, SBuf2);
	StrCat(SBuf, " credits.");
	setLabelText(form, PayBackMaxDebtLabel, SBuf);

	int button = FrmDoDialog(form);

	GetField(form, PayBackPayBackField, SBuf, amountH);
	long amount = SBuf[0] == '\0' ? 0 : StrAToI(SBuf);
	FrmDeleteForm(form);

	if (button == PayBackEverythingButton)
		PayBack(99999);
	else if (button != PayBackNothingButton)
		PayBack(amount);
}


// The original's ShowBank
void
BankPanel::UpdateFromGame()
{
	bool playing = NameCommander[0] != '\0' && CurForm != MainForm;
	if (!playing)
		return;

	fDebt->SetValue(Debt);
	fMaxLoan->SetValue(MaxLoan());
	fPayBack->SetEnabled(Debt > 0);
	fLoan->SetLamp(true, Debt > 0 ? kRed : kGreen);

	fShipValue->SetValue(CurrentShipPriceWithoutCargo(true));
	fNoClaim->SetValue(std::min<long>(NoClaim, 90));
	fNoClaimNote->SetText(NoClaim == 90 ? "(maximum)" : "");
	fCosts->SetValue(InsuranceMoney());
	fInsurance->SetLabel(Insurance ? "Stop insurance" : "Buy insurance");
	fInsurance->SetKeyColor(Insurance ? kKeyRed : kKeyGreen);
	fInsuranceInset->SetLamp(Insurance, kGreen);

	fCash->SetValue(Credits);
}

}	// namespace


Panel*
CreateBankPanel()
{
	return new BankPanel();
}
