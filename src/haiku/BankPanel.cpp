// The Bank tab: the original's Bank screen, loans and insurance
#include <Button.h>
#include <LayoutBuilder.h>
#include <SpaceLayoutItem.h>
#include <StringView.h>
#include <Window.h>

#include <algorithm>
#include <string>

#include "Hooks.h"
#include "Messages.h"
#include "Panel.h"
#include "Game.h"

namespace {

enum Action { kGetLoan, kPayBack, kInsurance };


BStringView*
Cell(const char* text = "", bool right = true)
{
	BStringView* view = new BStringView("cell", text);
	view->SetAlignment(right ? B_ALIGN_RIGHT : B_ALIGN_LEFT);
	view->SetExplicitAlignment(BAlignment(right ? B_ALIGN_RIGHT : B_ALIGN_LEFT,
		B_ALIGN_VERTICAL_CENTER));
	return view;
}


BStringView*
Heading(const char* text)
{
	BStringView* view = Cell(text, false);
	BFont bold(be_bold_font);
	view->SetFont(&bold);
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
			BButton*	_Button(const char* label, Action action);
			void		_Act(Action action);
			void		_GetLoan();
			void		_PayBack();

			BStringView*	fDebt;
			BStringView*	fMaxLoan;
			BStringView*	fShipValue;
			BStringView*	fNoClaim;
			BStringView*	fCosts;
			BStringView*	fCash;
			BButton*	fGetLoan;
			BButton*	fPayBack;
			BButton*	fInsurance;
};


BankPanel::BankPanel()
	:
	Panel("Bank")
{
	fDebt = Cell();
	fMaxLoan = Cell();
	fShipValue = Cell();
	fNoClaim = Cell();
	fCosts = Cell();
	fCash = Cell();
	fGetLoan = _Button("Get loan" B_UTF8_ELLIPSIS, kGetLoan);
	fPayBack = _Button("Pay back" B_UTF8_ELLIPSIS, kPayBack);
	fInsurance = _Button("Stop insurance", kInsurance);

	BLayoutBuilder::Group<>(this, B_VERTICAL, B_USE_DEFAULT_SPACING)
		.SetInsets(B_USE_WINDOW_INSETS)
		.AddGrid(B_USE_DEFAULT_SPACING, B_USE_HALF_ITEM_SPACING)
			.Add(Heading("Loan"), 0, 0)
			.Add(Cell("Current debt:", false), 0, 1)
			.Add(fDebt, 1, 1)
			.Add(Cell("Maximum loan:", false), 0, 2)
			.Add(fMaxLoan, 1, 2)
			.AddGroup(B_HORIZONTAL, B_USE_DEFAULT_SPACING, 0, 3, 3)
				.Add(fGetLoan)
				.Add(fPayBack)
				.AddGlue()
			.End()
			.Add(BSpaceLayoutItem::CreateVerticalStrut(B_USE_DEFAULT_SPACING), 0, 4)
			.Add(Heading("Insurance"), 0, 5)
			.Add(Cell("Current ship:", false), 0, 6)
			.Add(fShipValue, 1, 6)
			.Add(Cell("No-claim:", false), 0, 7)
			.Add(fNoClaim, 1, 7)
			.Add(Cell("Costs:", false), 0, 8)
			.Add(fCosts, 1, 8)
			.AddGroup(B_HORIZONTAL, B_USE_DEFAULT_SPACING, 0, 9, 3)
				.Add(fInsurance)
				.AddGlue()
			.End()
			.Add(BSpaceLayoutItem::CreateGlue(), 2, 0)
		.End()
		.AddGlue()
		.AddGroup(B_HORIZONTAL)
			.AddGlue()
			.Add(fCash)
		.End();
}


BButton*
BankPanel::_Button(const char* label, Action action)
{
	BMessage* message = new BMessage(kMsgPanelButton);
	message->AddInt32("action", action);
	return new BButton(label, message);
}


void
BankPanel::AttachedToWindow()
{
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

	fDebt->SetText((std::to_string(Debt) + " cr.").c_str());
	fMaxLoan->SetText((std::to_string(MaxLoan()) + " cr.").c_str());
	fPayBack->SetEnabled(Debt > 0);

	fShipValue->SetText((std::to_string(CurrentShipPriceWithoutCargo(true)) + " cr.").c_str());
	std::string noClaim = std::to_string(std::min<long>(NoClaim, 90)) + "%";
	if (NoClaim == 90)
		noClaim += " (maximum)";
	fNoClaim->SetText(noClaim.c_str());
	fCosts->SetText((std::to_string(InsuranceMoney()) + " cr. daily").c_str());
	fInsurance->SetLabel(Insurance ? "Stop insurance" : "Buy insurance");

	fCash->SetText(("Cash: " + std::to_string(Credits) + " cr.").c_str());
}

}	// namespace


Panel*
CreateBankPanel()
{
	return new BankPanel();
}
