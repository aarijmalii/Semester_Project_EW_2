clc; clear; close all;

%% UDP Setup
u = udpport("LocalPort", 4210);
disp('Waiting for ESP32...');

%% Figure
fig = figure('Name','RC Car Map',...
             'Color',[0.95 0.95 0.95],...
             'Position',[50 50 800 800],...
             'MenuBar','none',...
             'ToolBar','none');

ax = axes('Color',[0.95 0.95 0.95]);
hold on; axis equal; axis off;
title('2D Room Map','FontSize',18,...
      'FontWeight','bold','Color',[0.2 0.2 0.2]);
xlim([-400 400]); ylim([-50 500]);

% Car
rectangle('Position',[-15 -15 30 30],...
          'Curvature',0.3,...
          'FaceColor',[0.2 0.4 0.8],...
          'EdgeColor',[0.1 0.2 0.6],...
          'LineWidth',2);
text(0,-35,'CAR',...
     'HorizontalAlignment','center',...
     'FontSize',10,'FontWeight','bold',...
     'Color',[0.2 0.4 0.8]);

% Plot handles
wallPlot = scatter(NaN,NaN,25,[0.2 0.2 0.2],'filled');
scanLine = plot([0 0],[0 0],'--',...
               'Color',[0.2 0.6 1.0],'LineWidth',1.5);
infoText = text(-380,470,'',...
               'FontSize',11,'Color',[0.3 0.3 0.3],...
               'FontWeight','bold');

xData = []; yData = [];
MAX_DIST = 350; MIN_DIST = 3;

%% Live Loop
disp('Mapping! Press Ctrl+C to stop.');

while ishandle(ax)
  try
    if u.NumBytesAvailable > 0
      raw = readline(u);
      raw = strtrim(raw);

      % Motion alert
      if contains(raw,'MOTION')
        title('MOTION DETECTED!',...
              'FontSize',18,'Color','red',...
              'FontWeight','bold');
        pause(2);
        title('2D Room Map','FontSize',18,...
              'FontWeight','bold',...
              'Color',[0.2 0.2 0.2]);
        continue;
      end

      % Parse angle,distance
      vals = str2double(strsplit(raw,','));
      if numel(vals)==2      && ...
         ~any(isnan(vals))   && ...
         vals(2)>=MIN_DIST   && ...
         vals(2)<=MAX_DIST

        angleDeg = vals(1);
        distCM   = vals(2);
        angleRad = deg2rad(angleDeg);
        x =  distCM * cos(angleRad);
        y =  distCM * sin(angleRad);

        xData(end+1) = x;
        yData(end+1) = y;

        set(wallPlot,'XData',xData,'YData',yData);
        set(scanLine,'XData',[0 x],'YData',[0 y]);
        set(infoText,'String',...
          sprintf('Angle: %d  Dist: %.1fcm  Points: %d',...
                   angleDeg,distCM,numel(xData)));
        drawnow limitrate;
      end
    end
  catch
    break;
  end
end

clear u;
disp('Map complete!');