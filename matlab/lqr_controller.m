Q = diag([10, 0.15, 250, 15]); 
R = 0.4;

Ts = 0.005;
sysd = c2d(G0, Ts);

[K, ~, P] = dlqr(sysd.A, sysd.B, Q, R); %lqr discrete-time

%% closed-loop
Acl = sys.A - sys.B*K;
sys_cl = ss(Acl, sys.B, sys.C, sys.D);

%% Test stabilità robusta con robstab
opt = robOptions('Display', 'on', 'Sensitivity', 'on');
[StabilityMargin, destabunc] = robstab(sys_cl, opt);