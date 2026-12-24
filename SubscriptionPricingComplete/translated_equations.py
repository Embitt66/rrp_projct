import numpy as np
def calculate(t, state, params):
    Quality = state[0]
    Potential = state[1]
    Subscribers = state[2]
    CashBalance = state[3]
    UnpaidObligations = state[4]
    FormerUsers = state[5]
    LostUsers = state[6]
    PendingExit = state[7]
    SmoothedDevelopmentBudget = state[8]
    EquilibriumConfidence = state[9]
    CumulativeProfit = state[10]
    Price = params['Price']
    InvestmentShare = params['InvestmentShare']
    AdShare = params['AdShare']
    InitialCapital = params['InitialCapital']
    DebtLimit = params['DebtLimit']
    RefPrice = 30
    MarketSize = 100000
    WOM_Rate = 0.15
    AdEffectiveness = 0.01
    BaseChurn = 0.025
    CostPerUser = 3
    FixedCosts = 350000
    BaseDevBudget = 50000
    LiquidityHorizon = 1
    InitialQuality = 0.5
    QualityInvestmentScale = 100000
    QualityDevelopmentTime = 3
    QualityLifetime = 36
    ReturnDelay = 6
    ReturnFraction = 0.7
    PermanentExitDelay = 12
    ValidatedPrice = np.where(((np.isfinite(Price)) & (Price > 0)),Price,0.0)
    Bankrupt = np.where(UnpaidObligations >= DebtLimit * (1.0 - 1e-13),1.0,0.0)
    MarketReplacementTime = 24
    InitialSubscribers = 0
    PopulationTolerance = 1e-06
    QualityTolerance = 1e-06
    DebtDriftTolerance = 1
    BudgetTolerance = 1e-05
    EquilibriumFilterTime = 6
    EquilibriumConfidenceThreshold = 0.99
    ValidatedAdShare = np.where(((np.isfinite(AdShare)) & (AdShare >= 0) & (AdShare <= 1)),AdShare,0.0)
    ValidatedInvestmentShare = np.where(((np.isfinite(InvestmentShare)) & (InvestmentShare >= 0) & (InvestmentShare <= 1)),InvestmentShare,0.0)
    Attractiveness = Quality * np.exp(1 - ValidatedPrice / RefPrice)
    OpCosts = Subscribers * CostPerUser
    InputsOK = np.where(((ValidatedPrice > 0) & (np.isfinite(InitialCapital)) & (InitialCapital >= 0) & (np.isfinite(DebtLimit)) & (DebtLimit > 0) & (np.isfinite(AdShare)) & (AdShare >= 0) & (AdShare <= 1) & (np.isfinite(InvestmentShare)) & (InvestmentShare >= 0) & (InvestmentShare <= 1) & (MarketSize > 0) & (RefPrice > 0) & (LiquidityHorizon > 0) & (QualityInvestmentScale > 0) & (QualityDevelopmentTime > 0) & (QualityLifetime > 0) & (ReturnDelay > 0) & (PermanentExitDelay > 0) & (MarketReplacementTime > 0) & (ReturnFraction >= 0) & (ReturnFraction <= 1) & (InitialQuality >= 0) & (InitialQuality <= 1) & (InitialSubscribers >= 0) & (InitialSubscribers <= MarketSize)),1.0,0.0)
    PopulationBalanceError = np.abs(Potential + Subscribers + FormerUsers + PendingExit + LostUsers - MarketSize)
    Operating = InputsOK * (1.0 - Bankrupt)
    NetResult = np.where(InputsOK > 0,CashBalance - UnpaidObligations - InitialCapital,0.0)
    IncomeFlow = Operating * ValidatedPrice * Subscribers
    OperatingObligations = Operating * (FixedCosts + OpCosts)
    QualityDecay = Operating * (Quality / QualityLifetime)
    ReturningUsers = Operating * FormerUsers / ReturnDelay
    PermanentExit = Operating * PendingExit / PermanentExitDelay
    TotalChurn = Operating * Subscribers * np.minimum(1.0, BaseChurn * (1.5 - Quality) * np.exp(np.minimum(ValidatedPrice / RefPrice - 1, 50)))
    MarketReplacement = Operating * LostUsers / MarketReplacementTime
    FinancialIdentityError = np.abs(NetResult - CumulativeProfit)
    Churn = TotalChurn * ReturnFraction
    AvailableFunds = IncomeFlow + Operating * np.maximum(0.0, CashBalance) / LiquidityHorizon
    Leaving = TotalChurn * (1.0 - ReturnFraction)
    LostDrift = PermanentExit - MarketReplacement
    PaidOperatingCosts = np.minimum(OperatingObligations, AvailableFunds)
    FormerDrift = Churn - ReturningUsers
    PendingDrift = Leaving - PermanentExit
    UnpaidOperatingCosts = OperatingObligations - PaidOperatingCosts
    DebtRepayment = np.minimum(np.maximum(0, UnpaidObligations) / LiquidityHorizon, np.maximum(0, AvailableFunds - PaidOperatingCosts))
    DevelopmentBudget = np.minimum(BaseDevBudget + IncomeFlow * ValidatedInvestmentShare, np.maximum(0, AvailableFunds - PaidOperatingCosts - DebtRepayment))
    UnpaidAccrual = UnpaidOperatingCosts
    AdBudget = DevelopmentBudget * ValidatedAdShare
    QualBudget = DevelopmentBudget * (1 - ValidatedAdShare)
    ExpensesFlow = PaidOperatingCosts + DebtRepayment + DevelopmentBudget
    AccruedExpenses = OperatingObligations + DevelopmentBudget
    DebtDrift = UnpaidAccrual - DebtRepayment
    BudgetTracking = (DevelopmentBudget - SmoothedDevelopmentBudget) / EquilibriumFilterTime
    BudgetResidual = np.abs(DevelopmentBudget - SmoothedDevelopmentBudget) / (np.maximum(1.0, DevelopmentBudget) * BudgetTolerance)
    NewUsers = Operating * (Potential * Attractiveness * (AdEffectiveness * AdBudget / (AdBudget + 5000.0) + WOM_Rate * Subscribers / MarketSize))
    Profit = IncomeFlow - AccruedExpenses
    QualityImprovement = Operating * ((1 - Quality) * QualBudget / (QualBudget + QualityInvestmentScale) / QualityDevelopmentTime)
    DebtResidual = np.abs(DebtDrift) / DebtDriftTolerance
    PotentialDrift = ReturningUsers + MarketReplacement - NewUsers
    SubscriberDrift = NewUsers - TotalChurn
    QualityDrift = QualityImprovement - QualityDecay
    ProfitAccumulation = Profit
    PopulationResidual = np.maximum(np.abs(PotentialDrift), np.maximum(np.abs(SubscriberDrift), np.maximum(np.abs(FormerDrift), np.maximum(np.abs(PendingDrift), np.abs(LostDrift))))) / (MarketSize * PopulationTolerance)
    QualityResidual = np.abs(QualityDrift) / QualityTolerance
    EquilibriumResidual = np.maximum(PopulationResidual, np.maximum(QualityResidual, np.maximum(DebtResidual, BudgetResidual)))
    EquilibriumCandidate = np.where(((Operating > 0.5) & (Subscribers > 1) & (Profit > 0) & (EquilibriumResidual <= 1.0)),1.0,0.0)
    ConfidenceChange = (EquilibriumCandidate - EquilibriumConfidence) / EquilibriumFilterTime
    EquilibriumPassed = np.where(((EquilibriumCandidate > 0.5) & (EquilibriumConfidence >= EquilibriumConfidenceThreshold)),1.0,0.0)
    EquilibriumScore = np.where(((EquilibriumPassed > 0.5) & (NetResult >= 0)),Profit,-1e100)
    return np.array([QualityImprovement - QualityDecay, ReturningUsers + MarketReplacement - NewUsers, NewUsers - Churn - Leaving, IncomeFlow - ExpensesFlow, UnpaidAccrual - DebtRepayment, Churn - ReturningUsers, PermanentExit - MarketReplacement, Leaving - PermanentExit, BudgetTracking, ConfidenceChange, ProfitAccumulation]), np.array([InputsOK, Operating, Bankrupt, NetResult, Profit, IncomeFlow, DevelopmentBudget, AdBudget, QualBudget, Quality, Subscribers, EquilibriumResidual, EquilibriumPassed, PopulationBalanceError, FinancialIdentityError, UnpaidObligations, CashBalance, EquilibriumConfidence, EquilibriumCandidate])
