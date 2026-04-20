import { AppContext } from '../Contexts/AppContext';
import { useContext, useEffect, useState } from 'react';
import { Trans, useTranslation } from 'react-i18next';
import { FormCheck, Row, FormLabel } from 'react-bootstrap';
import { NavLink } from 'react-router-dom';
import * as yup from 'yup';

import Section from '../Components/Section';
import FormSelect from '../Components/FormSelect';
import boards from '../Data/Boards.json';
import { SPI_BLOCKS } from '../Data/Peripherals';
import WebApi from '../Services/WebApi';
import { AddonPropTypes } from '../Pages/AddonsConfigPage';

export const imuScheme = {
	IMUEnabled: yup.number().label('IMU Input Enabled'),
	imuSpiBlock1: yup
		.number()
		.label('IMU SPI Block')
		.validateSelectionWhenValue('IMUEnabled', SPI_BLOCKS),
	imuCsPin1: yup.number().label('IMU CS Pin'),
	imuEnableCalibration: yup
		.number()
		.label('IMU Enable Calibration')
		.validateRangeWhenValue('IMUEnabled', 0, 1),
};

export const imuState = {
	IMUEnabled: 0,
	imuSpiBlock1: 0,
	imuCsPin1: -1,
	imuEnableCalibration: 0,
};

const IMU = ({ values, errors, handleChange, handleCheckbox }: AddonPropTypes) => {
	const {
		getAvailablePeripherals,
		getSelectedPeripheral,
		setLoading,
		usedPins,
	} = useContext(AppContext);
	const [csPins, setCsPins] = useState<Array<{ pin: number; hwcs: boolean }>>([]);

	const { t } = useTranslation();

	const handlePeripheralChange = (e) => {
		let device = getSelectedPeripheral('spi', e.target.value);
		handleChange(e);
	};

	const getAvailableCsPins = async (spiBlock: number) => {
		const csPins = [];

		const peripheralOptions = await WebApi.getPeripheralOptions(setLoading);
		if (
			peripheralOptions.peripheral[`spi${spiBlock}`] &&
			peripheralOptions.peripheral[`spi${spiBlock}`].cs > -1
		)
			csPins.push({
				pin: peripheralOptions.peripheral[`spi${spiBlock}`].cs,
				hwcs: true,
			});

		const availablePins = [
			...Array(boards[import.meta.env.VITE_GP2040_BOARD].maxPin + 1).keys(),
		].filter((p) => (usedPins || []).indexOf(p) === -1); // Filter out used pins

		csPins.push(...availablePins.map((pin) => ({ pin, hwcs: false })));

		return csPins;
	};

	useEffect(() => {
		async function fetchData() {
			const csPins = await getAvailableCsPins(values.imuSpiBlock1);
			setCsPins(csPins);
		}

		fetchData();
	}, [usedPins]);

	return (
		<Section title={
			<a
				href="https://gp2040-ce.info/add-ons/imu"
				target="_blank"
				className="text-reset text-decoration-none"
			>
				{t('AddonsConfig:imu-header-text')}
			</a>
		}
		>
			<div
				id="IMUInputOptions"
				hidden={!(values.IMUEnabled && getAvailablePeripherals('spi'))}
			>
				<div className="alert alert-info" role="alert">
					The RX, SCK, and TX pins are configured in <a href="../peripheral-mapping" className="alert-link">Peripheral Mapping</a>
				</div>
                <div className="alert alert-success" role="alert"> 
                    IMUs can be on the same SPI block or different blocks entirely.
				</div>
				<Row className="mb-3">
					{getAvailablePeripherals('spi') ? (
						<FormSelect
							label={t('AddonsConfig:imu-block-label')}
							name="imuSpiBlock1"
							className="form-select-sm"
							groupClassName="col-sm-3 mb-3"
							value={values.imuSpiBlock1}
							error={errors.imuSpiBlock1}
							isInvalid={Boolean(errors.imuSpiBlock1)}
							onChange={handlePeripheralChange}
						>
							{getAvailablePeripherals('spi').map((o, i) => (
								<option key={`spiBlock-option-${i}`} value={o.value}>
									{o.label}
								</option>
							))}
						</FormSelect>
					) : (
						''
					)}
					<FormSelect
						label={t('AddonsConfig:imu-cs-pin')}
						name="imuCsPin1"
						className="form-select-sm"
						groupClassName="col-sm-3 mb-3"
						value={values.imuCsPin1}
						error={errors.imuCsPin1}
						isInvalid={Boolean(errors.imuCsPin1)}
						onChange={handleChange}
					>
						{csPins.map((p, i) => (
							<option key={`cs-pin-select-${i}`} value={p.pin}>
								{p.pin}
								{p.hwcs ? ' (HW)' : ''}
							</option>
						))}
					</FormSelect>
				</Row>
				<Row>
					<FormCheck
						label={t('AddonsConfig:imu-enable-calibration')}
						type="switch"
						id="IMUEnableCalibration"
						className="col-sm-3 ms-3"
						isInvalid={false}
						checked={Boolean(values.imuEnableCalibration)}
						onChange={(e) => {
							handleCheckbox('imuEnableCalibration');
							handleChange(e);
						}}
					/>
				</Row>
			</div>
			{getAvailablePeripherals('spi') ? (
				<FormCheck
					label={t('Common:switch-enabled')}
					type="switch"
					id="IMUButton"
					reverse
					isInvalid={false}
					checked={
						Boolean(values.IMUEnabled) && getAvailablePeripherals('spi')
					}
					onChange={(e) => {
						handleCheckbox('IMUEnabled');
						handleChange(e);
					}}
				/>
			) : (
				<FormLabel>
					<Trans
						ns="PeripheralMapping"
						i18nKey="peripheral-toggle-unavailable"
						values={{ name: 'SPI' }}
					>
						<NavLink to="/peripheral-mapping">
							{t('PeripheralMapping:header-text')}
						</NavLink>
					</Trans>
				</FormLabel>
			)}
		</Section>
	);
};

export default IMU;
