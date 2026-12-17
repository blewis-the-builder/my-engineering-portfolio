function params = suspensionParams()

%% Mass properties

params.mA = 0.00281;       % kg wheel
params.mC = 0.322;         % kg chassis


%% Geometry

params.rW = 0.022575;      % m wheel radius

params.Ln = 0.035;         % m natural spring length

params.h_c = 0.123825;     % m chassis height

params.L_c = 0.1651;       % m half chassis length

% params.a = 0.0285;       % half distance between springs
params.a = 0.0239;

%% Spring

params.k = 293.44;         % N/m


%% Gravity

params.g = 9.81;           % m/s^2


%% Inertia

% Wheel assumed solid disk

params.Izz_A = 0.5*params.mA*params.rW^2;


% Chassis rectangle

params.Izz_C = (1/12)*params.mC*(params.L_c^2 + params.h_c^2);


end